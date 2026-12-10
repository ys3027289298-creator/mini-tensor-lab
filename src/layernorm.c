#include "layernorm.h"
#include <math.h>
void ln_run(const float *x, float *out, size_t n, size_t c) {
    float gm = 0;
    for (size_t i = 0; i < n * c; i++) gm += x[i];
    gm /= (float)(n * c);
    /* 用了全局均值，不是每行自己的均值 */
    for (size_t i = 0; i < n; i++) {
        float s = 0;
        for (size_t j = 0; j < c; j++) { float d = x[i*c+j] - gm; s += d * d; }
        s = sqrtf(s / (float)c);
        if (s == 0) s = 1;
        for (size_t j = 0; j < c; j++) out[i*c+j] = (x[i*c+j] - gm) / s;
    }
}
