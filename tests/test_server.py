from __future__ import annotations

import io
import sys
from pathlib import Path

from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from server.server import FruitClassifier, create_app


def _make_png(mode: str = "RGBA", color=(30, 180, 40, 255)) -> io.BytesIO:
    buf = io.BytesIO()
    Image.new(mode, (64, 64), color).save(buf, format="PNG")
    buf.seek(0)
    return buf


def test_home_serves_detector_ui_and_health():
    app = create_app(FruitClassifier(predictor=lambda _: 0.1))
    client = app.test_client()

    home = client.get("/")
    assert home.status_code == 200
    assert b"DEMETER" in home.data

    health = client.get("/health")
    assert health.status_code == 200
    assert health.get_json()["status"] == "ok"


def test_predict_handles_rgba_png_and_matches_ui_contract():
    app = create_app(FruitClassifier(predictor=lambda _: 0.82))
    client = app.test_client()

    resp = client.post(
        "/predict",
        data={"image": (_make_png("RGBA"), "fruit.png")},
        content_type="multipart/form-data",
    )
    assert resp.status_code == 200
    data = resp.get_json()
    assert data["result"] == "INFECTED"
    assert data["infected"] == 0.82
    assert data["healthy"] == 0.18
    assert resp.headers.get("Access-Control-Allow-Origin") == "*"


def test_predict_healthy_and_missing_image_400():
    app = create_app(FruitClassifier(predictor=lambda _: 0.12))
    client = app.test_client()

    ok = client.post(
        "/predict",
        data={"image": (_make_png("RGB", (20, 200, 30)), "good.png")},
        content_type="multipart/form-data",
    )
    assert ok.status_code == 200
    assert ok.get_json()["result"] == "HEALTHY"

    bad = client.post("/predict")
    assert bad.status_code == 400


def test_fleet_scout_to_worker_task_queues():
    app = create_app(FruitClassifier(predictor=lambda _: 0.1))
    client = app.test_client()

    # Empty queues initially
    assert client.get("/worker1_task").get_json()["has_task"] is False
    assert client.get("/worker2_task").get_json()["has_task"] is False

    # Scout reports an infected AND dry cell -> queues both worker1 & worker2
    scout = client.post(
        "/scout_data",
        json={"x": 2, "y": 1, "soil_moisture": 1200, "infected": True},
    )
    assert scout.status_code == 201
    assert len(scout.get_json()["queued_tasks"]) == 2

    t1 = client.get("/worker1_task").get_json()
    assert t1["has_task"] is True
    assert (t1["x"], t1["y"]) == (2, 1)
    assert t1["action"] == "cut_and_fertilize"

    t2 = client.get("/worker2_task").get_json()
    assert t2["has_task"] is True
    assert t2["action"] == "water"

    done = client.post(f"/tasks/{t1['id']}/complete")
    assert done.status_code == 200
    assert done.get_json()["task"]["status"] == "completed"

    grid = client.get("/grid").get_json()["cells"]
    assert len(grid) == 1 and grid[0]["infected"] is True
