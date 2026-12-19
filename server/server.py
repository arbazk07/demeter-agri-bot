from __future__ import annotations

from collections import deque
from dataclasses import asdict, dataclass
from datetime import datetime, timezone
import io
import os
from pathlib import Path
import socket
import threading
from typing import Callable, Optional

from flask import Flask, jsonify, request, send_from_directory
import numpy as np
from PIL import Image

REPO_ROOT = Path(__file__).resolve().parents[1]
DEFAULT_MODEL_PATH = REPO_ROOT / "ml" / "fruit_model_optimized.tflite"
WEB_DIR = REPO_ROOT / "web"

MOISTURE_DRY_THRESHOLD = int(os.getenv("MOISTURE_DRY_THRESHOLD", "2200"))


@dataclass
class FleetTask:
    id: int
    worker: str  # "worker1" (cutter/fertilizer) or "worker2" (tanker)
    x: int
    y: int
    action: str
    status: str = "pending"
    created_at: str = ""


class FruitClassifier:
    """Thread-safe wrapper around TFLite (ai-edge-litert / tflite-runtime / tensorflow)."""

    def __init__(self, model_path: Path = DEFAULT_MODEL_PATH, predictor: Optional[Callable[[np.ndarray], float]] = None):
        self._lock = threading.Lock()
        self._predictor = predictor
        self._interpreter = None
        self._input_details = None
        self._output_details = None
        self.input_size = 224
        self.backend = "custom" if predictor else "unloaded"

        if predictor is None and model_path.exists():
            self._load_tflite(model_path)

    def _load_tflite(self, model_path: Path) -> None:
        interp_cls = None
        for mod_name, attr in (
            ("ai_edge_litert.interpreter", "Interpreter"),
            ("tflite_runtime.interpreter", "Interpreter"),
            ("tensorflow.lite", "Interpreter"),
        ):
            try:
                mod = __import__(mod_name, fromlist=[attr])
                interp_cls = getattr(mod, attr)
                self.backend = mod_name
                break
            except Exception:
                continue

        if interp_cls is None:
            self.backend = "heuristic-fallback"
            return

        self._interpreter = interp_cls(model_path=str(model_path))
        self._interpreter.allocate_tensors()
        self._input_details = self._interpreter.get_input_details()
        self._output_details = self._interpreter.get_output_details()
        self.input_size = int(self._input_details[0]["shape"][1])

    def predict_pil(self, img: Image.Image) -> dict:
        rgb = img.convert("RGB").resize((self.input_size, self.input_size))
        arr = np.asarray(rgb, dtype=np.float32) / 255.0
        batch = np.expand_dims(arr, axis=0)

        with self._lock:
            if self._predictor is not None:
                infected = float(self._predictor(batch))
            elif self._interpreter is not None:
                self._interpreter.set_tensor(self._input_details[0]["index"], batch)
                self._interpreter.invoke()
                output = self._interpreter.get_tensor(self._output_details[0]["index"])
                infected = float(output[0][0])
            else:
                # Deterministic color heuristic fallback when TFLite runtime is unavailable
                r_mean = float(arr[:, :, 0].mean())
                g_mean = float(arr[:, :, 1].mean())
                b_mean = float(arr[:, :, 2].mean())
                dark_brown_score = max(0.0, min(1.0, (r_mean - b_mean) * 0.7 + (0.5 - g_mean) * 0.6))
                infected = dark_brown_score

        infected = max(0.0, min(1.0, infected))
        healthy = round(1.0 - infected, 4)
        infected = round(infected, 4)
        label = "INFECTED" if infected >= 0.5 else "HEALTHY"
        return {
            "result": label,
            "infected": infected,
            "healthy": healthy,
            "confidence": infected if label == "INFECTED" else healthy,
            "backend": self.backend,
        }


def create_app(classifier: Optional[FruitClassifier] = None) -> Flask:
    app = Flask(__name__)
    clf = classifier or FruitClassifier()
    state_lock = threading.Lock()
    grid_state: dict[str, dict] = {}
    worker1_queue: deque[FleetTask] = deque()
    worker2_queue: deque[FleetTask] = deque()
    tasks_by_id: dict[int, FleetTask] = {}
    next_task_id = [1]

    @app.after_request
    def _add_cors(resp):
        resp.headers["Access-Control-Allow-Origin"] = "*"
        resp.headers["Access-Control-Allow-Headers"] = "Content-Type"
        resp.headers["Access-Control-Allow-Methods"] = "GET, POST, OPTIONS"
        return resp

    @app.route("/", methods=["GET"])
    def home():
        if (WEB_DIR / "detector.html").exists():
            return send_from_directory(str(WEB_DIR), "detector.html")
        return "DEMETER Server is running. Send POST requests to /predict"

    @app.route("/health", methods=["GET"])
    def health():
        return jsonify({"status": "ok", "backend": clf.backend, "input_size": clf.input_size})

    @app.route("/predict", methods=["POST"])
    def predict():
        if "image" not in request.files:
            return jsonify({"error": "Missing multipart file field 'image'"}), 400
        try:
            file = request.files["image"]
            img = Image.open(io.BytesIO(file.read()))
            result = clf.predict_pil(img)
            return jsonify(result)
        except Exception as exc:
            return jsonify({"error": str(exc)}), 400

    @app.route("/scout_data", methods=["POST"])
    def scout_data():
        data = request.get_json(silent=True) or {}
        try:
            x = int(data["x"])
            y = int(data["y"])
            moisture = int(data.get("soil_moisture", 3000))
            infected = bool(data.get("infected", False))
        except (KeyError, TypeError, ValueError):
            return jsonify({"error": "Payload must include integer x and y coordinates"}), 400

        now_iso = datetime.now(timezone.utc).isoformat()
        created_tasks: list[dict] = []
        with state_lock:
            grid_state[f"{x},{y}"] = {
                "x": x,
                "y": y,
                "soil_moisture": moisture,
                "infected": infected,
                "updated_at": now_iso,
            }
            if infected:
                t = FleetTask(
                    id=next_task_id[0],
                    worker="worker1",
                    x=x,
                    y=y,
                    action="cut_and_fertilize",
                    created_at=now_iso,
                )
                next_task_id[0] += 1
                worker1_queue.append(t)
                tasks_by_id[t.id] = t
                created_tasks.append(asdict(t))
            if moisture < MOISTURE_DRY_THRESHOLD:
                t = FleetTask(
                    id=next_task_id[0],
                    worker="worker2",
                    x=x,
                    y=y,
                    action="water",
                    created_at=now_iso,
                )
                next_task_id[0] += 1
                worker2_queue.append(t)
                tasks_by_id[t.id] = t
                created_tasks.append(asdict(t))

        return jsonify({"ok": True, "cell": f"{x},{y}", "queued_tasks": created_tasks}), 201

    @app.route("/grid", methods=["GET"])
    def get_grid():
        with state_lock:
            return jsonify({"cells": list(grid_state.values())})

    @app.route("/worker1_task", methods=["GET"])
    def worker1_task():
        with state_lock:
            if not worker1_queue:
                return jsonify({"has_task": False})
            task = worker1_queue.popleft()
            task.status = "dispatched"
            return jsonify({"has_task": True, **asdict(task)})

    @app.route("/worker2_task", methods=["GET"])
    def worker2_task():
        with state_lock:
            if not worker2_queue:
                return jsonify({"has_task": False})
            task = worker2_queue.popleft()
            task.status = "dispatched"
            return jsonify({"has_task": True, **asdict(task)})

    @app.route("/tasks/<int:task_id>/complete", methods=["POST"])
    def complete_task(task_id: int):
        with state_lock:
            task = tasks_by_id.get(task_id)
            if not task:
                return jsonify({"error": "Task not found"}), 404
            task.status = "completed"
            return jsonify({"ok": True, "task": asdict(task)})

    return app


app = create_app()


def _detect_lan_ip() -> str:
    try:
        s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        s.connect(("8.8.8.8", 80))
        ip = s.getsockname()[0]
        s.close()
        return ip
    except OSError:
        return "127.0.0.1"


if __name__ == "__main__":
    ip = _detect_lan_ip()
    print(f"\n{'=' * 50}")
    print("DEMETER Server Started")
    print(f"Web UI  : http://{ip}:5000/")
    print(f"Predict : http://{ip}:5000/predict")
    print(f"{'=' * 50}\n")
    app.run(host="0.0.0.0", port=5000, debug=False)
