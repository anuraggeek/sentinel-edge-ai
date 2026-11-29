<div align="center">

# 🛡️ Sentinel

**An edge-AI security patrol robot. Three microcontrollers, two neural networks, zero cloud.**

It patrols your home, **sees** people with an on-device vision model, **hears** glass breaking or an alarm with an on-device audio model, and sends a photo to your phone.

[![CI](https://github.com/anuraggeek/sentinel-edge-ai/actions/workflows/ci.yml/badge.svg)](https://github.com/anuraggeek/sentinel-edge-ai/actions/workflows/ci.yml)
[![Simulator](https://img.shields.io/badge/▶_try_it-browser_simulator-22d3ee)](https://anuraggeek.github.io/sentinel-edge-ai/)
[![Release](https://img.shields.io/github/v/release/anuraggeek/sentinel-edge-ai?include_prereleases&color=22c55e)](https://github.com/anuraggeek/sentinel-edge-ai/releases)
![Audio model](https://img.shields.io/badge/audio_model-87.4%25_·_22.6_KB_int8-f59e0b)
![Boards](https://img.shields.io/badge/STM32F401_·_ESP32_·_ESP32--CAM-0b3d91)
[![License](https://img.shields.io/badge/license-MIT-blue)](LICENSE)

<img src="docs/assets/demo.gif" width="760" alt="Sentinel simulator: the robot patrols three rooms, spots an intruder with its camera, stops to watch and sends a phone alert">

[**▶ Try the simulator**](https://anuraggeek.github.io/sentinel-edge-ai/) · [Getting started](docs/getting-started.md) · [Wiring](docs/wiring.md) · [Architecture](docs/architecture.md) · [The AI models](docs/ml.md)

</div>

---

## ✨ What it does

| | |
|---|---|
| 🚶 **Patrols** | Follows walls room to room with 3 time-of-flight sensors, steers around furniture, and backs away from stairs or no-go tape with 4 floor sensors. |
| 👁️ **Sees** | The ESP32-CAM runs a **person-detection CNN** (TensorFlow Lite Micro, int8) on every frame. Two positive frames in a row = alert. |
| 👂 **Hears** | The hub ESP32 listens through an INMP441 mic and runs **our own sound model**: glass break · knock · alarm · dog bark · footsteps. |
| 🧠 **Reacts** | Sound → the robot stops and turns a full circle so the camera can look. Person → it stops and watches. |
| 📱 **Alerts** | Telegram message with a camera photo, plus a live dashboard at `http://sentinel.local`. |
| 🔒 **Private** | No audio or video ever leaves the house; only the alert does. |

## 🧩 System

```mermaid
flowchart LR
    subgraph Robot["🤖 Robot base · STM32F401 Black Pill"]
        TOF["3 × VL53L0X<br>walls & furniture"] --> BRAIN["patrol.c<br>state machine"]
        LINE["4 × TCRT5000<br>stairs / edges"] --> BRAIN
        IR["IR remote"] --> BRAIN
        BRAIN --> MOT["TB6612FNG<br>2 × N20 motors"]
    end
    subgraph Hub["🧠 Hub · ESP32"]
        MIC["INMP441 mic"] --> SND["sound CNN<br>22.6 KB int8"]
        SND --> LOGIC["alert logic"]
        LOGIC --> WEB["dashboard<br>sentinel.local"]
    end
    subgraph Cam["📷 Camera · ESP32-CAM"]
        OV["OV2640"] --> PD["person CNN<br>96×96 int8"]
    end
    BRAIN <-- "UART · TEL / START, HOLD, INVESTIGATE" --> LOGIC
    PD -- "UART · PERSON 87" --> LOGIC
    LOGIC -- "Wi-Fi" --> TG["📱 Telegram"]
    PD -- "photo" --> TG
```

Each board does one job: the Black Pill handles real-time motor control, the ESP32-CAM handles vision, and the ESP32 hub handles audio, networking and decisions. They talk over simple text UARTs you can read with any serial monitor. Details in [docs/architecture.md](docs/architecture.md).

## 🚀 Quick start

```bash
git clone https://github.com/anuraggeek/sentinel-edge-ai.git && cd sentinel-edge-ai
cp firmware/common/secrets.example.h firmware/common/secrets.h   # add Wi-Fi + Telegram

make -C firmware/blackpill flash               # robot base (ST-Link)
pio run -d firmware/esp32-cam -t upload        # camera
pio run -d firmware/esp32-hub -t upload        # hub, then open http://sentinel.local
```

No hardware yet? **[Open the simulator](https://anuraggeek.github.io/sentinel-edge-ai/)**. It runs the same patrol logic, and with *Use my microphone* it runs the **real trained sound model in your browser**.

Full guide: [docs/getting-started.md](docs/getting-started.md) · Pin-by-pin wiring: [docs/wiring.md](docs/wiring.md)

## 🧠 The AI

**Sound events: trained for this project** ([details](docs/ml.md))

| | |
|---|---|
| Data | [ESC-50](https://github.com/karolpiczak/ESC-50): glass breaking, door knock, siren + alarm clock, dog, footsteps, and 44 other classes as "background" |
| Input | 1 s of 16 kHz audio → 49 × 40 log-mel spectrogram, every 0.5 s |
| Model | 4-layer CNN, 15,334 parameters, **22.6 KB** int8 |
| Accuracy | **87.4 %** on ESC-50 fold 5, which the model never saw in training |
| On device | a firing class must win **two windows in a row**, to cut false alarms |

The spectrogram is computed by **three implementations**: Python (training), C (ESP32) and JavaScript (simulator). The tests check they agree to within 0.001, so the model sees the same numbers it was trained on.

**Person detection:** the TensorFlow Lite Micro *person detection* model (MobileNet, 96 × 96 grayscale, int8, Apache 2.0), running on the ESP32-CAM.

## 🖥️ Simulator

<p align="center"><img src="docs/assets/simulator.png" width="760" alt="Simulator: house map with patrol trail, robot camera view, sound classifier bars and Telegram-style alerts"></p>

- **Patrol logic:** a line-by-line port of [`patrol.c`](firmware/blackpill/Src/app/patrol.c): wall following, obstacle avoidance, stairs edge, investigate, hold.
- **Sensors:** ray-cast ToF sensors, corner floor sensors, and a 96 × 96 grayscale camera view like the ESP32-CAM's input.
- **Hearing:** the real model and front end on your microphone, or buttons for simulated events.
- **Phone:** the same alert texts the hub sends, with the camera snapshot.

## 📁 Repository layout

```
firmware/
├── blackpill/      STM32F401 robot base, bare-metal C, Makefile, unit tests
│   └── Src/app/patrol.c        ← the patrol brain (pure C, tested on PC)
├── esp32-cam/      person detection + photo alerts (PlatformIO)
├── esp32-hub/      sound AI + dashboard + Telegram + links (PlatformIO)
│   └── src/audio_features.c    ← log-mel front end, identical to ml/features.py
└── common/         shared config, Telegram client, secrets template
ml/                 train the sound model, export to C and JSON
docs/               simulator (GitHub Pages) + guides
tests/              Python ↔ C ↔ JS feature parity tests
```

## ✅ Status

- [x] Patrol brain with unit tests, firmware builds for all three boards in CI
- [x] Sound model trained and exported; front end verified identical in Python, C and JS
- [x] Browser simulator with the real audio model
- [ ] Assemble and test on real hardware: tune wall distance, ToF angles, mic gain
- [ ] Record room-specific sounds and fine-tune the audio model on them
- [ ] Battery monitoring and return-to-dock

> **Honest note:** everything builds and the logic is tested, but the hardware hasn't been assembled yet. Expect to tune thresholds on the real robot. Issues and PRs welcome.

## 🙏 Credits

- Robot base drivers come from my [nsumo-blackpill](https://github.com/anuraggeek/nsumo-blackpill) project, a port of the [Artful Bytes](https://www.youtube.com/@artfulbytes) Nsumo series.
- Person detection model and TFLite Micro: © TensorFlow Authors (Apache 2.0), packaged for ESP32 by [TensorFlowLite_ESP32](https://github.com/tanakamasayuki/Arduino_TensorFlowLite_ESP32).
- Sound data: K. J. Piczak, *ESC: Dataset for Environmental Sound Classification* (CC BY-NC 3.0).

## 📄 License

Code: [MIT](LICENSE). The **trained sound model** is derived from ESC-50 (CC BY-NC 3.0), so it is for **non-commercial use** only. Retrain it on your own recordings for commercial use; see [docs/ml.md](docs/ml.md) and [NOTICE](NOTICE).
