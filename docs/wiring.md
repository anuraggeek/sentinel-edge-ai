# Wiring

Three boards, one battery, one common ground.

```mermaid
flowchart LR
    BAT["18650 cell<br>3.0–4.2 V"] --> BOOST["5 V boost<br>(e.g. MT3608, ≥1 A)"]
    BAT --> VM["TB6612FNG VM<br>(motor supply)"]
    BOOST --> BP["Black Pill 5V"]
    BOOST --> HUB["ESP32 DevKit 5V/VIN"]
    BOOST --> CAM["ESP32-CAM 5V"]
    BP <-->|"PA11 TX → GPIO16<br>PA12 RX ← GPIO17"| HUB
    CAM <-->|"GPIO14 TX → GPIO18<br>GPIO15 RX ← GPIO19"| HUB
```

> ⚠️ **Connect every GND together** (battery, boost, all three boards, TB6612FNG). UARTs don't work without a shared ground.
> The ESP32-CAM draws current spikes of ~300 mA when Wi-Fi transmits; a weak supply causes brown-out resets. Give it the 5 V rail, not 3.3 V.

## Robot base: STM32F401 Black Pill

Same pins as [nsumo-blackpill](https://github.com/anuraggeek/nsumo-blackpill/blob/main/docs/hardware.md), plus the hub link on USART6.

| Pin | Function | Connects to |
|---|---|---|
| PA0 / PA1 / PA2 / PA3 | ADC1 IN0–3 | TCRT5000 front-left / front-right / back-left / back-right |
| PA4 / PA5 / PA6 | GPIO out | VL53L0X XSHUT left / front / right |
| PA7 | GPIO in | VL53L0X front GPIO1 (optional) |
| PA9 / PA10 | USART1 TX / RX | USB-UART for debug logs (optional) |
| **PA11** | **USART6 TX** | **Hub GPIO16 (RX2)** |
| **PA12** | **USART6 RX** | **Hub GPIO17 (TX2)** |
| PB0 | TIM3 CH3 capture | TSOP38238 IR receiver OUT |
| PB6 / PB7 | I2C1 SCL / SDA | all three VL53L0X |
| PB8 / PB9 | TIM4 CH3 / CH4 PWM | TB6612FNG PWMA / PWMB |
| PB12 / PB13 | GPIO out | TB6612FNG AIN1 / AIN2 (left motor) |
| PB14 / PB15 | GPIO out | TB6612FNG BIN1 / BIN2 (right motor) |
| PC13 | on-board LED | on while patrolling |

PA11/PA12 are also the Black Pill's USB data pins, so leave the USB-C port unplugged while the hub is connected. Flash with the ST-Link as usual.

**Sensor placement**
- ToF **front** facing forward; **left** and **right** facing sideways at 90°. The right one drives the wall following.
- TCRT5000s at the four corners, 3–8 mm above the floor.
- **No-go tape vs stairs:** by default a sensor fires on **white** (white tape on a darker floor). For real drop-offs (table edge, stairs) build with `make EDGE=cliff`, which fires when nothing reflects back.

## Hub: ESP32 DevKit (38-pin)

| ESP32 pin | Connects to |
|---|---|
| GPIO26 | INMP441 **SCK** |
| GPIO25 | INMP441 **WS** |
| GPIO33 | INMP441 **SD** |
| GND | INMP441 **L/R** (selects the left channel) and GND |
| 3V3 | INMP441 **VDD** |
| GPIO16 (RX2) | Black Pill PA11 |
| GPIO17 (TX2) | Black Pill PA12 |
| GPIO18 (RX1) | ESP32-CAM GPIO14 |
| GPIO19 (TX1) | ESP32-CAM GPIO15 |

Mount the mic facing up and away from the motors; motor noise is the main source of false alarms.

## Camera: ESP32-CAM (AI-Thinker)

| ESP32-CAM pin | Connects to |
|---|---|
| GPIO14 | Hub GPIO18 (link TX) |
| GPIO15 | Hub GPIO19 (link RX) |
| 5V / GND | 5 V rail / GND |

The ESP32-CAM has no USB. Flash it with a USB-UART adapter (U0TXD, U0RXD, GND, 5 V) while **GPIO0 is tied to GND**, then remove that link and reset. No SD card is used, so GPIO14/15 are free.

Point the camera forward at about the height of the robot's top plate. The robot is low, so a slight upward tilt (10–15°) helps it see whole people, not just legs.
