# Demeter Agri-Bot

Autonomous precision-agriculture robotics prototype combining **ESP32 / ESP32-CAM firmware** (v1 single-rover + v2 multi-robot Scout/Worker fleet), a **Flask + TensorFlow Lite fruit-disease inference server**, and a **mobile camera detector web UI**.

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
- [ ] Move Wi-Fi credentials and server host into a gitignored `firmware/common/secrets.h` with a committed `secrets.example.h`
- [ ] Fix `firmware/worker-arm/worker_arm.ino` compilation & memory safety: return value structs (`std::vector<GridPoint>`) instead of freed `Node*` (Use-After-Free), initialize `Node::g = INFINITY` so A\* actually expands neighbors, add `#include <algorithm>`, and implement motor helpers + `performCutting()`
- [ ] Fix `firmware/scout/scout.ino`: define missing `setupPins()`, resolve the GPIO 14 pin collision (`TRIG_RIGHT` vs `ARM_SHOULDER`), and implement arm/camera capture routines
- [ ] Fix `server/server.py` <-> `web/detector.html` contract: return `{"result": "INFECTED" | "HEALTHY", "infected": ..., "healthy": ...}`, add `.convert("RGB")`, guard `interpreter.invoke()` with a `threading.Lock()`, serve `detector.html` directly from Flask, and add `server/requirements.txt` (`ai-edge-litert` / `tflite-runtime`)

### P1 — Fleet Coordination, PlatformIO & Tests
- [ ] Implement `/scout_data`, `/worker1_task`, and `/worker2_task` task-queue endpoints in `server/server.py` backed by shared orchard grid state
- [ ] Complete truncated pathfinding/WebSocket functions in `firmware/rover-v1/rover_v1.ino` and replace blocking `delay()` loops with non-blocking `millis()` state machines
- [ ] Migrate sketches to PlatformIO (`platformio.ini`) with shared motor/A\* headers, native C++ A\* unit tests, and `pytest` API tests

### P2 — Portfolio Polish
- [ ] Add a system architecture Mermaid diagram, hardware BOM/pinout tables, and hosted demo video/GIF links
