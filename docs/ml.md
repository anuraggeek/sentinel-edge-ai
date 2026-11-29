# The AI models

## 1. Sound events (trained for Sentinel)

### Results

Evaluated on **ESC-50 fold 5**, recordings the model never saw during training (2,680 one-second windows):

| | |
|---|---|
| Float accuracy | 87.0 % |
| **int8 accuracy** (what runs on the ESP32) | **87.4 %** |
| Size | **22.6 KB** int8 · 15,334 parameters |

| true \ predicted | background | glass_break | knock | alarm | dog_bark | footsteps | recall |
|---|---|---|---|---|---|---|---|
| **background** | 1834 | 22 | 21 | 85 | 50 | 73 | 88 % |
| **glass_break** | 3 | 26 | 0 | 0 | 0 | 0 | 90 % |
| **knock** | 2 | 0 | 69 | 0 | 0 | 4 | 92 % |
| **alarm** | 26 | 0 | 0 | 242 | 0 | 0 | 90 % |
| **dog_bark** | 29 | 0 | 0 | 0 | 77 | 0 | 73 % |
| **footsteps** | 16 | 0 | 7 | 0 | 0 | 94 | 80 % |

**Reading it honestly:** event sounds are caught 73–92 % of the time per window. About 12 % of single background windows are mistaken for an event, mostly "alarm" (other tonal sounds) and "footsteps". That's why the hub only alerts when the **same class wins two windows in a row** (1 s) and adds a 15 s cooldown. Fine-tuning on your own room's sounds (below) is the best way to cut false alarms further.

### Pipeline

```mermaid
flowchart LR
    A["ESC-50<br>2,000 clips"] --> B["resample 16 kHz<br>1 s windows, 0.25 s hop"]
    B --> C["keep audible windows<br>mix events into<br>background at 5–20 dB"]
    C --> D["log-mel 49×40<br>(features.py)"]
    D --> E["CNN<br>train folds 1–4"]
    E --> F["int8 quantise<br>test fold 5"]
    F --> G["audio_model_data.cc<br>(ESP32)"]
    F --> H["audio_model.json<br>(browser)"]
```

| Sentinel class | ESC-50 categories |
|---|---|
| glass_break | glass_breaking |
| knock | door_wood_knock |
| alarm | siren, clock_alarm |
| dog_bark | dog |
| footsteps | footsteps |
| background | the other 44 categories, plus synthetic quiet-room noise |

### Front end: one spec, three implementations

| Step | Value |
|---|---|
| Sample rate / window | 16 kHz / 1 s |
| Frame / hop | 512 (32 ms) / 320 (20 ms) → **49 frames** |
| Window | periodic Hann |
| Spectrum | 512-point FFT, power |
| Mel bands | **40**, 125–7500 Hz, HTK formula |
| Output | `log(mel + 1e-6)` minus the mean of the whole window (cancels microphone gain) |

[`ml/features.py`](../ml/features.py) is the reference. [`audio_features.c`](../firmware/esp32-hub/src/audio_features.c) (ESP32) and [`sentinel-audio.js`](sentinel-audio.js) (simulator) implement the same steps, with filterbank tables generated from Python by [`ml/gen_tables.py`](../ml/gen_tables.py). [`tests/test_features.py`](../tests/test_features.py) fails if either drifts.

### Model

```
Input 49×40×1
Conv 3×3 ×8  + ReLU → MaxPool 2×2
Conv 3×3 ×16 + ReLU → MaxPool 2×2
Conv 3×3 ×32 + ReLU → MaxPool 2×2
Conv 3×3 ×32 + ReLU → GlobalAveragePool → Dropout 0.3 → Dense 6 (softmax)
```

About 1.5 M multiply-adds per inference, which fits easily in the 0.5 s budget on an ESP32.

### Retrain it

```bash
pip install -r ml/requirements.txt
git clone https://github.com/karolpiczak/ESC-50.git ../ESC-50     # ~600 MB
cd ml && python train_audio.py --esc50 ../../ESC-50 && python gen_tables.py
```

This rewrites `firmware/esp32-hub/src/audio_model_data.cc`, `docs/model/audio_model.json` and `ml/out/report.md`. Training takes about 3 minutes on a laptop CPU.

### Make it yours (recommended, and required for commercial use)

ESC-50 is licensed CC BY-NC, so the bundled model is **non-commercial**. To fine-tune on your own home, or to build a commercial product:

1. Record 1–3 s WAV clips at 16 kHz in the room where Sentinel will patrol: 30+ per event class, and lots of normal-life "background".
2. Put them in the same folder layout (`audio/` + a CSV like `meta/esc50.csv`) and point `--esc50` at it, or mix them with ESC-50 for non-commercial use.
3. Retrain, check `ml/out/report.md`, flash the hub.

## 2. Person detection (ESP32-CAM)

| | |
|---|---|
| Model | TensorFlow Lite Micro *person detection* (MobileNet v1 0.25, Visual Wake Words) |
| Input | 96 × 96 grayscale, int8 |
| Output | person / no person |
| Size | ~300 KB int8 |
| License | Apache 2.0, © TensorFlow Authors |
| Sentinel rule | 2 consecutive frames ≥ 70 % → `PERSON` event, then 15 s cooldown |

Because the robot is low, people appear from below. If you get misses, tilt the camera up 10–15° or lower `kPersonThreshold` in [`esp32-cam/src/main.cpp`](../firmware/esp32-cam/src/main.cpp).
