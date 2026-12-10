#include "pad.h"
void pd_right(const float *x, float *out, size_t n, size_t c, size_t pad) {
    for (size_t i = 0; i < n; i++) {
        for (size_t j = 0; j < c; j++) out[i * (c + pad) + j] = x[i * c + j];
        /* 补零那段没写，输出里留着上一次的值 */
    }
}
