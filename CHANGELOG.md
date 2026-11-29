# Changelog

Format: [Keep a Changelog](https://keepachangelog.com/en/1.1.0/) · Versions: [SemVer](https://semver.org/)

## [0.1.0] - 2026-11-29

### Added
- Robot base (STM32F401): patrol brain with wall following, obstacle avoidance, floor-edge safety,
  investigate and hold behaviours; USART6 link to the hub; PC unit tests.
- Camera (ESP32-CAM): TFLite Micro person detection, Telegram photo alerts, `/photo.jpg`.
- Hub (ESP32 + INMP441): sound-event CNN (87.4 % int8 accuracy, 22.6 KB), web dashboard,
  Telegram alerts, relays commands to the robot.
- Training pipeline on ESC-50 with C and JSON exports; Python ↔ C ↔ JS front-end parity tests.
- Browser simulator with the real sound model on the microphone.
- CI for all three boards, GitHub Pages deploy, release builds with merged ESP32 images.
