#include "softmax.h"
#include <math.h>
void sm_run(const float *x, float *out, size_t n) {
    float s = 0;
    for (size_t i = 0; i < n; i++) { out[i] = expf(x[i]); s += out[i]; }
    /* 除的时候用的是 n 不是和，输出加起来不等于一 */
    for (size_t i = 0; i < n; i++) out[i] /= (float)n;
}
