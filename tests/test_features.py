"""Check that the C front end (ESP32) matches the Python one used for training."""
import ctypes
import subprocess
import sys
import tempfile
from pathlib import Path

import numpy as np

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "ml"))
import features as F  # noqa: E402

SRC = ROOT / "firmware" / "esp32-hub" / "src"


def build_lib():
    lib = Path(tempfile.mkdtemp()) / "libaudiofeat.so"
    subprocess.check_call(["cc", "-O2", "-shared", "-fPIC", "-I", str(SRC), str(SRC / "audio_features.c"), "-lm", "-o", str(lib)])
    return ctypes.CDLL(str(lib))


def c_logmel(lib, x):
    out = np.zeros(F.N_FRAMES * F.N_MELS, dtype=np.float32)
    fp = ctypes.POINTER(ctypes.c_float)
    lib.features_logmel(x.ctypes.data_as(fp), out.ctypes.data_as(fp))
    return out.reshape(F.N_FRAMES, F.N_MELS)


def test_c_matches_python():
    lib = build_lib()
    rng = np.random.default_rng(0)
    t = np.arange(F.WINDOW_SAMPLES) / F.SAMPLE_RATE
    signals = {
        "noise": rng.normal(0, 0.1, F.WINDOW_SAMPLES),
        "tone_1k": 0.5 * np.sin(2 * np.pi * 1000 * t),
        "chirp": 0.3 * np.sin(2 * np.pi * (200 + 3000 * t) * t),
        "quiet": rng.normal(0, 1e-4, F.WINDOW_SAMPLES),
    }
    for name, s in signals.items():
        x = s.astype(np.float32)
        diff = np.abs(c_logmel(lib, x) - F.logmel(x)).max()
        print(f"{name:8s} max |C - Python| = {diff:.2e}")
        assert diff < 5e-3, name  # float32 vs float64 rounding in near-empty bins


def test_js_matches_python():
    """docs/sentinel-audio.js (browser simulator) must match too. Needs Node.js."""
    import json, shutil
    if not shutil.which("node"):
        print("node not found, skipping JS check")
        return
    rng = np.random.default_rng(1)
    t = np.arange(F.WINDOW_SAMPLES) / F.SAMPLE_RATE
    x = (0.2 * np.sin(2 * np.pi * 440 * t) + rng.normal(0, 0.05, F.WINDOW_SAMPLES)).astype(np.float32)
    js = f"""
      const A = require({json.dumps(str(ROOT / "docs" / "sentinel-audio.js"))});
      const x = Float32Array.from(JSON.parse(require("fs").readFileSync(0, "utf8")));
      process.stdout.write(JSON.stringify(Array.from(A.logmel(x))));
    """
    out = subprocess.check_output(["node", "-e", js], input=json.dumps(x.tolist()), text=True)
    diff = np.abs(np.array(json.loads(out)).reshape(F.N_FRAMES, F.N_MELS) - F.logmel(x)).max()
    print(f"js       max |JS - Python| = {diff:.2e}")
    assert diff < 5e-3


if __name__ == "__main__":
    test_c_matches_python()
    test_js_matches_python()
    print("OK")
