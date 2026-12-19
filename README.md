# Demeter Agri-Bot

Autonomous precision-agriculture robotics prototype combining **ESP32 / ESP32-CAM firmware** (v1 single-rover + v2 multi-robot Scout/Worker fleet), a **Flask + TensorFlow Lite fruit-disease inference server**, and a **mobile camera detector web UI**.

## Fleet Architecture

```mermaid
flowchart LR
    S["Scout Robot (ESP32 + ESP32-CAM)\nGrid sweep, soil moisture, fruit check"] -- "POST /scout_data" --> F["Flask + TFLite Server\n(server/server.py)"]
    M["Mobile Browser\n(web/detector.html)"] -- "POST /predict" --> F
    F -- "GET /worker1_task" --> W1["Worker 1 (ESP32 Cutter/Fertilizer)\nValue-safe A* pathfinding"]
    F -- "GET /worker2_task" --> W2["Worker 2 (ESP32 Water Tanker)\nValue-safe A* pathfinding"]
```

## Project Layout

```text
demeter-agri-bot/
├── firmware/
│   ├── esp32-cam/         # AI-Thinker ESP32-CAM RGB565 rotten-fruit detector (v1)
│   ├── rover-v1/          # ESP32 grid-navigation rover & 4-DOF servo arm (v1)
│   ├── scout/             # Multi-robot Scout node (v2)
│   ├── worker-arm/        # Worker 1 cutter/fertilizer robot with A* pathfinding (v2)
│   ├── worker-tanker/     # Worker 2 tanker robot prototype (v2)
│   └── demeter-tflite/    # On-device TFLite Micro sketch (v2)
├── server/                # Flask + TensorFlow Lite inference API (`server.py`)
├── web/                   # Mobile browser camera frontend (`detector.html`)
├── ml/                    # Quantized `.tflite` model + C header converter script
└── docs/                  # Hardware wiring pinout diagram (`car-pins.png`)
```

> **Setup Note:** Hardcoded Wi-Fi credentials and local LAN IPs have been replaced with placeholders (`YOUR_WIFI_SSID`, `YOUR_WIFI_PASSWORD`, `YOUR_SERVER_IP`). To regenerate the C header for on-device TFLite inference, run `python ml/convert_to_header.py`.

## Planned Improvements

### P0 — Security, Compilation & API Contract Fixes
- [x] Move Wi-Fi credentials and server host into a gitignored `firmware/common/secrets.h` with a committed `firmware/common/secrets.example.h`
- [x] Fix `firmware/worker-arm/worker_arm.ino` compilation & memory safety: extract value-safe `firmware/common/astar.hpp` (`std::vector<GridPoint>`, `g = INFINITY`, zero Use-After-Free) and shared `firmware/common/motor_control.hpp`
- [x] Fix `firmware/scout/scout.ino`: define `setupPins()`, resolve GPIO 14 collision (`TRIG_RIGHT` -> GPIO 4), and implement arm/camera capture & `/scout_data` telemetry
- [x] Fix `server/server.py` <-> `web/detector.html` contract: return `{"result": "INFECTED" | "HEALTHY", "infected": ..., "healthy": ...}`, add `.convert("RGB")`, guard `interpreter.invoke()` with `threading.Lock()`, serve `detector.html` directly from Flask, and add `server/requirements.txt`

### P1 — Fleet Coordination & Tests
- [x] Implement `/scout_data`, `/grid`, `/worker1_task`, `/worker2_task`, `/tasks/<id>/complete`, and `/health` fleet endpoints in `server/server.py`
- [x] Add native C++ A\* unit tests (`tests/test_astar.cpp`), Flask API `pytest` suite (`tests/test_server.py`), and GitHub Actions CI (`.github/workflows/ci.yml`)
- [ ] *(Optional hardware follow-up)* Migrate Arduino `.ino` files to PlatformIO (`platformio.ini`) and replace remaining motor `delay()` calls with non-blocking `millis()` state machines

### P2 — Portfolio Polish
- [x] Add Mermaid fleet architecture diagram to README
