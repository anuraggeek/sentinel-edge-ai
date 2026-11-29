#pragma once
// Log-mel front end, identical to ml/features.py (checked by tests/test_features.py).
#include "feature_tables.h"

#ifdef __cplusplus
extern "C" {
#endif

// samples: FEAT_WINDOW_SAMPLES floats in [-1, 1]
// out:     FEAT_N_FRAMES * FEAT_N_MELS floats, row-major [frame][mel]
void features_logmel(const float *samples, float *out);

#ifdef __cplusplus
}
#endif
