"""Sentinel audio front end: the single source of truth for the log-mel features.

The same steps are implemented in C (firmware/esp32-hub/src/audio_features.c) and
JavaScript (docs/index.html). tests/test_features.py checks that C and Python
agree; change all three together.

    16 kHz mono, 1 s window (16000 samples)
    frame 512 samples (32 ms), hop 320 (20 ms)  -> 49 frames
    periodic Hann window, |FFT|^2, 40 mel bands (125..7500 Hz, HTK mel)
    log(mel + 1e-6), then subtract the mean of the whole window
    (makes the features independent of microphone gain)
"""

import numpy as np

SAMPLE_RATE = 16000
WINDOW_SAMPLES = 16000
FRAME_LEN = 512
HOP = 320
N_FFT = 512
N_MELS = 40
F_MIN = 125.0
F_MAX = 7500.0
N_FRAMES = 1 + (WINDOW_SAMPLES - FRAME_LEN) // HOP  # 49
LOG_EPS = 1e-6

CLASSES = ["background", "glass_break", "knock", "alarm", "dog_bark", "footsteps"]


def _hz_to_mel(f):
    return 2595.0 * np.log10(1.0 + f / 700.0)


def _mel_to_hz(m):
    return 700.0 * (10.0 ** (m / 2595.0) - 1.0)


def hann_window():
    n = np.arange(FRAME_LEN)
    return (0.5 - 0.5 * np.cos(2.0 * np.pi * n / FRAME_LEN)).astype(np.float32)


def mel_filterbank():
    """Triangular filters, shape (N_MELS, N_FFT // 2 + 1)."""
    n_bins = N_FFT // 2 + 1
    bin_hz = np.arange(n_bins) * SAMPLE_RATE / N_FFT
    mel_pts = np.linspace(_hz_to_mel(F_MIN), _hz_to_mel(F_MAX), N_MELS + 2)
    hz_pts = _mel_to_hz(mel_pts)
    fb = np.zeros((N_MELS, n_bins), dtype=np.float32)
    for m in range(N_MELS):
        lo, mid, hi = hz_pts[m], hz_pts[m + 1], hz_pts[m + 2]
        up = (bin_hz - lo) / (mid - lo)
        down = (hi - bin_hz) / (hi - mid)
        fb[m] = np.maximum(0.0, np.minimum(up, down))
    return fb


_WIN = hann_window()
_FB = mel_filterbank()


def logmel(samples):
    """samples: float32 array of WINDOW_SAMPLES in [-1, 1]. Returns (N_FRAMES, N_MELS)."""
    x = np.asarray(samples, dtype=np.float32)
    assert x.shape == (WINDOW_SAMPLES,)
    out = np.empty((N_FRAMES, N_MELS), dtype=np.float32)
    for t in range(N_FRAMES):
        frame = x[t * HOP : t * HOP + FRAME_LEN] * _WIN
        spec = np.fft.rfft(frame, n=N_FFT)
        power = (spec.real**2 + spec.imag**2).astype(np.float32)
        out[t] = np.log(_FB @ power + LOG_EPS)
    return out - out.mean()


def mel_table_nonzero():
    """Sparse form used by C/JS: for each band, first bin and its weights."""
    bands = []
    for m in range(N_MELS):
        nz = np.nonzero(_FB[m])[0]
        bands.append((int(nz[0]), _FB[m, nz[0] : nz[-1] + 1].tolist()))
    return bands
