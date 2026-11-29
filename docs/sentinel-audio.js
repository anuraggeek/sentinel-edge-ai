/* Sentinel audio AI for the browser: the same log-mel front end as ml/features.py and
 * firmware/esp32-hub/src/audio_features.c, and a small CNN runner for the weights exported
 * by ml/train_audio.py (docs/model/audio_model.json). Works in browsers and in Node (tests). */
(function (root) {
  "use strict";
  const SR = 16000, WIN = 16000, FRAME = 512, HOP = 320, NFFT = 512, NMELS = 40;
  const NFRAMES = 1 + Math.floor((WIN - FRAME) / HOP); // 49
  const FMIN = 125, FMAX = 7500, EPS = 1e-6;

  const hann = new Float32Array(FRAME);
  for (let n = 0; n < FRAME; n++) hann[n] = 0.5 - 0.5 * Math.cos((2 * Math.PI * n) / FRAME);

  const hzToMel = (f) => 2595 * Math.log10(1 + f / 700);
  const melToHz = (m) => 700 * (Math.pow(10, m / 2595) - 1);
  const NBINS = NFFT / 2 + 1;
  const fb = []; // [mel] -> {start, w: Float32Array}
  (function buildFilterbank() {
    const lo = hzToMel(FMIN), hi = hzToMel(FMAX);
    const pts = [];
    for (let i = 0; i < NMELS + 2; i++) pts.push(melToHz(lo + ((hi - lo) * i) / (NMELS + 1)));
    for (let m = 0; m < NMELS; m++) {
      const w = new Float32Array(NBINS);
      let first = -1, last = -1;
      for (let k = 0; k < NBINS; k++) {
        const hz = (k * SR) / NFFT;
        const up = (hz - pts[m]) / (pts[m + 1] - pts[m]);
        const down = (pts[m + 2] - hz) / (pts[m + 2] - pts[m + 1]);
        w[k] = Math.max(0, Math.min(up, down));
        if (w[k] > 0) { if (first < 0) first = k; last = k; }
      }
      fb.push({ start: first, w: w.slice(first, last + 1) });
    }
  })();

  const cosT = new Float32Array(NFFT / 2), sinT = new Float32Array(NFFT / 2);
  for (let i = 0; i < NFFT / 2; i++) { cosT[i] = Math.cos((-2 * Math.PI * i) / NFFT); sinT[i] = Math.sin((-2 * Math.PI * i) / NFFT); }
  function fft(re, im) {
    const n = re.length;
    for (let i = 1, j = 0; i < n; i++) {
      let bit = n >> 1;
      for (; j & bit; bit >>= 1) j ^= bit;
      j ^= bit;
      if (i < j) { let t = re[i]; re[i] = re[j]; re[j] = t; t = im[i]; im[i] = im[j]; im[j] = t; }
    }
    for (let len = 2; len <= n; len <<= 1) {
      const step = n / len;
      for (let i = 0; i < n; i += len) {
        for (let k = 0; k < len / 2; k++) {
          const wr = cosT[k * step], wi = sinT[k * step];
          const a = i + k, b = a + len / 2;
          const xr = re[b] * wr - im[b] * wi, xi = re[b] * wi + im[b] * wr;
          re[b] = re[a] - xr; im[b] = im[a] - xi; re[a] += xr; im[a] += xi;
        }
      }
    }
  }

  /** samples: Float32Array(16000) in [-1, 1] -> Float32Array(49*40), row-major [frame][mel] */
  function logmel(samples) {
    const out = new Float32Array(NFRAMES * NMELS);
    const re = new Float32Array(NFFT), im = new Float32Array(NFFT);
    let sum = 0;
    for (let t = 0; t < NFRAMES; t++) {
      for (let i = 0; i < NFFT; i++) { re[i] = i < FRAME ? samples[t * HOP + i] * hann[i] : 0; im[i] = 0; }
      fft(re, im);
      for (let m = 0; m < NMELS; m++) {
        const { start, w } = fb[m];
        let acc = 0;
        for (let k = 0; k < w.length; k++) { const b = start + k; acc += w[k] * (re[b] * re[b] + im[b] * im[b]); }
        const v = Math.log(acc + EPS);
        out[t * NMELS + m] = v; sum += v;
      }
    }
    const mean = sum / out.length;
    for (let i = 0; i < out.length; i++) out[i] -= mean;
    return out;
  }

  // ---- tiny CNN runner (Conv2D same+ReLU, MaxPool2D 2x2, GlobalAveragePooling2D, Dense softmax)
  function conv2d(x, h, w, cin, W, B) {
    const cout = B.length, y = new Float32Array(h * w * cout);
    for (let i = 0; i < h; i++) for (let j = 0; j < w; j++) for (let o = 0; o < cout; o++) {
      let acc = B[o];
      for (let di = 0; di < 3; di++) {
        const ii = i + di - 1; if (ii < 0 || ii >= h) continue;
        for (let dj = 0; dj < 3; dj++) {
          const jj = j + dj - 1; if (jj < 0 || jj >= w) continue;
          const xo = (ii * w + jj) * cin, wk = W[di][dj];
          for (let c = 0; c < cin; c++) acc += x[xo + c] * wk[c][o];
        }
      }
      y[(i * w + j) * cout + o] = acc > 0 ? acc : 0;
    }
    return y;
  }
  function maxpool(x, h, w, c) {
    const ho = Math.floor(h / 2), wo = Math.floor(w / 2), y = new Float32Array(ho * wo * c);
    for (let i = 0; i < ho; i++) for (let j = 0; j < wo; j++) for (let k = 0; k < c; k++) {
      let m = -Infinity;
      for (let a = 0; a < 2; a++) for (let b = 0; b < 2; b++) m = Math.max(m, x[((2 * i + a) * w + 2 * j + b) * c + k]);
      y[(i * wo + j) * c + k] = m;
    }
    return { y, h: ho, w: wo };
  }

  function predict(model, feats) {
    let x = feats, h = NFRAMES, w = NMELS, c = 1;
    for (const L of model.layers) {
      if (L.type === "Conv2D") { x = conv2d(x, h, w, c, L.w, L.b); c = L.b.length; }
      else if (L.type === "MaxPooling2D") { const r = maxpool(x, h, w, c); x = r.y; h = r.h; w = r.w; }
      else if (L.type === "GlobalAveragePooling2D") {
        const y = new Float32Array(c);
        for (let p = 0; p < h * w; p++) for (let k = 0; k < c; k++) y[k] += x[p * c + k] / (h * w);
        x = y;
      } else if (L.type === "Dense") {
        const n = L.b.length, z = new Float32Array(n);
        for (let o = 0; o < n; o++) { let a = L.b[o]; for (let i = 0; i < x.length; i++) a += x[i] * L.w[i][o]; z[o] = a; }
        const mx = Math.max(...z); let s = 0;
        for (let o = 0; o < n; o++) { z[o] = Math.exp(z[o] - mx); s += z[o]; }
        for (let o = 0; o < n; o++) z[o] /= s;
        x = z;
      }
    }
    return Array.from(x);
  }

  const api = { SR, WIN, NFRAMES, NMELS, logmel, predict };
  if (typeof module !== "undefined" && module.exports) module.exports = api;
  else root.SentinelAudio = api;
})(this);
