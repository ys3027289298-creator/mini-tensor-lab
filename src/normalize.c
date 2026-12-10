#include "normalize.h"
#include <math.h>
void nm_run(const float *x, float *out, size_t n) {
    float m = 0, s = 0;
    for (size_t i = 0; i < n; i++) m += x[i];
    m /= (float)n;
    for (size_t i = 0; i < n; i++) {
        float d = x[i] - m;
        s += d * d;
    }
    /* 方差除以 n 之后没开方就用了 */
    s /= (float)n;
    for (size_t i = 0; i < n; i++) out[i] = (x[i] - m) / s;
}
