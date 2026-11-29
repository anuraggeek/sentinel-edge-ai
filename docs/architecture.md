# Architecture

## Who does what

| Board | Job | Why this board |
|---|---|---|
| **STM32F401 Black Pill** | Real-time motion: sensors → patrol brain → motors, 100 Hz loop | Deterministic, no RTOS or Wi-Fi jitter; drivers already proven in Nsumo |
| **ESP32-CAM** | Vision: person detection at ~1–2 fps, photo capture | Camera + PSRAM on one cheap board |
| **ESP32 hub** | Hearing, decisions, Wi-Fi: sound CNN, dashboard, Telegram | Dual core: microphone DMA on core 0, everything else on core 1 |

Splitting the work keeps every part simple. If Wi-Fi drops, the robot keeps patrolling safely. If the camera crashes, the hub and robot don't care.

## The patrol brain (`firmware/blackpill/Src/app/patrol.c`)

Pure C: no registers, no timers, no globals. Each loop it gets one snapshot (`now`, three ranges, the floor-edge state, an optional command) and returns a motor command. That's why it can be unit-tested on a PC (`make host-tests`) and ported line-for-line to the simulator.

```mermaid
stateDiagram-v2
    [*] --> IDLE
    IDLE --> PATROL: START (hub / IR OK)
    PATROL --> AVOID: front under 220 mm
    AVOID --> PATROL: front clear or 1.5 s
    PATROL --> INVESTIGATE: hub heard a sound
    INVESTIGATE --> PATROL: 8 × (turn 45°, look 0.9 s)
    PATROL --> HOLD: camera saw a person
    HOLD --> PATROL: 10 s without a new detection
    PATROL --> EDGE: floor edge
    AVOID --> EDGE: floor edge
    INVESTIGATE --> EDGE: floor edge
    EDGE --> PATROL: reverse 0.4 s, turn away 0.55 s
    PATROL --> IDLE: STOP
```

**Priorities:** a command is handled first, then a floor edge overrides everything except IDLE and MANUAL (safety beats curiosity), then the current state runs.

**Wall following (right hand):** keep the right wall at 180 ± 60 mm. Too far: wide right arc. Too close: wide left arc. Wall gone: arc right (a corner or doorway). Still gone after 3 s: drive straight until something is ahead. Without that last rule the robot circles forever in big rooms; the simulator caught this before any hardware existed.

## Data flow for an alert

```mermaid
sequenceDiagram
    participant M as INMP441
    participant H as Hub ESP32
    participant R as Black Pill
    participant C as ESP32-CAM
    participant T as Telegram
    M->>H: 16 kHz audio (I2S DMA)
    Note over H: every 0.5 s: log-mel → CNN<br/>"glass_break" 91 %, twice in a row
    H->>R: INVESTIGATE
    H->>T: "heard glass_break (91%), robot is looking around"
    Note over R: turns 45°, stops 0.9 s, ×8
    Note over C: person CNN on every frame<br/>2 frames ≥ 70 %
    C->>H: PERSON 87
    C->>T: photo "person detected (87%)"
    H->>R: HOLD
    Note over R: stops and watches for 10 s
```

## Link protocol

Plain text, 115200 8N1, one message per line, so you can debug with any serial monitor. Unknown lines are ignored, so each board can be updated on its own.

| From → to | Message | Meaning |
|---|---|---|
| hub → robot | `START` / `STOP` | begin / end patrol |
| hub → robot | `INVESTIGATE` | look around (sound heard) |
| hub → robot | `HOLD` | stop and watch (person seen) |
| hub → robot | `MAN F` · `MAN B` · `MAN L` · `MAN R` | manual drive, 0.6 s per message |
| robot → hub | `TEL <state> <front> <left> <right> <edge>` | telemetry every 250 ms (65535 = nothing in range) |
| cam → hub | `CAMIP <ip>` | camera's address, for the dashboard photo |
| cam → hub | `PERSON <percent>` | confirmed person detection |

## Timing

| What | Rate |
|---|---|
| Robot loop / ToF update | ~100 Hz / ~30 Hz |
| Robot telemetry | 4 Hz |
| Sound inference | 2 Hz (1 s window, 50 % overlap) |
| Person inference | ~1–2 fps on ESP32-CAM |
| Alert cooldown | 15 s per event type |

## Tests

| Test | Runs | Checks |
|---|---|---|
| `make -C firmware/blackpill host-tests` | PC | patrol states, wall following, edge priority, investigate, hold, protocol parsing |
| `python tests/test_features.py` | PC | C and JS log-mel match the Python front end the model was trained on |
| CI | every push | all of the above, plus firmware builds for all three boards, clang-format and cppcheck |
