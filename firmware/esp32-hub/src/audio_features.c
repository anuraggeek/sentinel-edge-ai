// Log-mel front end, identical to ml/features.py (checked by tests/test_features.py).
#include "audio_features.h"
#include <math.h>
#include <string.h>

#define N_BINS (FEAT_N_FFT / 2 + 1)

// In-place iterative radix-2 FFT on interleaved re/im floats (n complex points).
static void fft(float *re, float *im, int n)
{
    for (int i = 1, j = 0; i < n; i++) {
        int bit = n >> 1;
        for (; j & bit; bit >>= 1) {
            j ^= bit;
        }
        j ^= bit;
        if (i < j) {
            float t = re[i];
            re[i] = re[j];
            re[j] = t;
            t = im[i];
            im[i] = im[j];
            im[j] = t;
        }
    }
    for (int len = 2; len <= n; len <<= 1) {
        const double ang = -2.0 * M_PI / len;
        for (int i = 0; i < n; i += len) {
            for (int k = 0; k < len / 2; k++) {
                const float wr = (float)cos(ang * k);
                const float wi = (float)sin(ang * k);
                const int a = i + k;
                const int b = a + len / 2;
                const float xr = re[b] * wr - im[b] * wi;
                const float xi = re[b] * wi + im[b] * wr;
                re[b] = re[a] - xr;
                im[b] = im[a] - xi;
                re[a] += xr;
                im[a] += xi;
            }
        }
    }
}

void features_logmel(const float *samples, float *out)
{
    static float re[FEAT_N_FFT];
    static float im[FEAT_N_FFT];
    double sum = 0.0;

    for (int t = 0; t < FEAT_N_FRAMES; t++) {
        const float *frame = samples + t * FEAT_HOP;
        for (int i = 0; i < FEAT_N_FFT; i++) {
            re[i] = (i < FEAT_FRAME_LEN) ? frame[i] * FEAT_HANN[i] : 0.0f;
            im[i] = 0.0f;
        }
        fft(re, im, FEAT_N_FFT);
        for (int m = 0; m < FEAT_N_MELS; m++) {
            float acc = 0.0f;
            const float *w = &MEL_WEIGHTS[MEL_OFFSET[m]];
            for (int k = 0; k < MEL_LEN[m]; k++) {
                const int bin = MEL_START[m] + k;
                acc += w[k] * (re[bin] * re[bin] + im[bin] * im[bin]);
            }
            const float v = logf(acc + FEAT_LOG_EPS);
            out[t * FEAT_N_MELS + m] = v;
            sum += v;
        }
    }
    const float mean = (float)(sum / (FEAT_N_FRAMES * FEAT_N_MELS));
    for (int i = 0; i < FEAT_N_FRAMES * FEAT_N_MELS; i++) {
        out[i] -= mean;
    }
}
