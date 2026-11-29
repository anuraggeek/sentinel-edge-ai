# Contributing

Ideas, bug reports and pull requests are welcome, especially results from real hardware.

1. Fork and branch: `git checkout -b feat/better-wall-following`
2. Keep the robot's decision logic in `firmware/blackpill/Src/app/patrol.c` free of hardware access, and
   mirror any change in `docs/index.html` (`patrolStep`) so the simulator stays honest.
3. If you touch the audio front end, change `ml/features.py`, `audio_features.c` and `sentinel-audio.js`
   together. `python tests/test_features.py` will tell you if they drift.
4. Run the checks CI runs:
   ```bash
   make -C firmware/blackpill format cppcheck host-tests
   python tests/test_features.py
   pio run -d firmware/esp32-cam && pio run -d firmware/esp32-hub
   ```
5. Commit with [Conventional Commits](https://www.conventionalcommits.org/) (`feat:`, `fix:`, `docs:` …) and open a PR.
