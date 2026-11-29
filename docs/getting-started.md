# Getting started

## 0. Try it without hardware

Open **<https://anuraggeek.github.io/sentinel-edge-ai/>**. Drag people around, add an intruder, press the sound buttons, or click **Use my microphone** and clap, knock or play a glass-breaking video on your phone.

## 1. Tools

| Tool | For | Install |
|---|---|---|
| Arm GNU Toolchain + make | Black Pill | see [nsumo-blackpill getting started](https://github.com/anuraggeek/nsumo-blackpill/blob/main/docs/getting-started.md) |
| ST-Link + STM32CubeProgrammer (or `st-flash`) | flashing the Black Pill | same guide |
| [PlatformIO](https://platformio.org/install/cli) | both ESP32 boards | `pip install platformio`, or the VS Code extension |
| USB-UART adapter (3.3 V) | flashing the ESP32-CAM | any CP2102 / CH340 board |
| Python 3.10+ | tests, retraining | optional |

## 2. Secrets

```bash
cp firmware/common/secrets.example.h firmware/common/secrets.h
```

Fill in your Wi-Fi details. For phone alerts:

1. In Telegram, message **@BotFather** → `/newbot` → copy the **token**.
2. Send any message to your new bot.
3. Open `https://api.telegram.org/bot<TOKEN>/getUpdates` and copy the number after `"chat":{"id":`. That's your **chat ID**.

`secrets.h` is git-ignored, so it never gets committed.

## 3. Flash the boards

**Robot base (Black Pill)**
```bash
cd firmware/blackpill
make                 # build
make flash           # flash over ST-Link
make EDGE=cliff flash   # use this if the floor sensors should detect stairs / table edges
```

**Hub (ESP32 DevKit)**: plug in over USB
```bash
pio run -d firmware/esp32-hub -t upload
pio device monitor -b 115200      # shows "dashboard: http://sentinel.local (192.168.x.x)"
```

**Camera (ESP32-CAM)**: connect a USB-UART adapter, tie **GPIO0 to GND**, power-cycle
```bash
pio run -d firmware/esp32-cam -t upload
```
Then remove the GPIO0 link and press reset.

## 4. First run

1. Wire everything as in [wiring.md](wiring.md) and power up.
2. Open **http://sentinel.local** (or the IP address the hub printed). The robot card should show `IDLE` with live ToF distances.
3. Put the robot next to a wall, **on its left side** (it follows the wall on its right), and press **Start patrol** or **OK** on the IR remote.
4. Clap or knock near the hub: the hearing bars move, and a real knock triggers a look-around.
5. Walk in front of the camera: the robot stops and your phone gets a photo.

## 5. Tune

| Symptom | Change |
|---|---|
| Hugs the wall too tight / too loose | `PATROL_WALL_TARGET_MM` in `patrol.h` |
| Bumps into furniture | raise `PATROL_FRONT_BLOCKED_MM` |
| Floor sensors fire on a normal floor | `LINE_WHITE_THRESHOLD` in `line.c`, or switch `EDGE=cliff` |
| Too many sound alerts | raise `kSoundThreshold` or `kConfirmWindows` in the hub's `main.cpp` |
| Misses people | tilt the camera up, or lower `kPersonThreshold` in the camera's `main.cpp` |

## 6. Run the tests

```bash
make -C firmware/blackpill host-tests     # patrol brain + protocol
python tests/test_features.py             # Python, C and JS front ends agree
```
