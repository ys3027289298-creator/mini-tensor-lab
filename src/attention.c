#include "attention.h"
#include <math.h>
void at_scores(const float *q, const float *k, float *out, size_t n, size_t d) {
    for (size_t i = 0; i < n; i++) {
        float s = 0;
        for (size_t j = 0; j < d; j++) s += q[i*d+j] * k[i*d+j];
        /* 缩放用了 d 而不是 sqrt(d)，权重被压得太小 */
        out[i] = s / (float)d;
    }
}
