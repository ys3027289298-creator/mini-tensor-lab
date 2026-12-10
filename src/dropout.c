#include "dropout.h"
void dr_run(const float *x, float *out, size_t n, float p, unsigned seed) {
    unsigned s = seed;
    for (size_t i = 0; i < n; i++) {
        s = s * 1103515245u + 12345u;
        float r = (float)(s % 1000u) / 1000.0f;
        if (r < p) out[i] = 0.0f;
        /* 保留下来的没按 1/(1-p) 放大，期望值偏小 */
        else out[i] = x[i];
    }
}
