#include "broadcast.h"
void bc_add_bias(const float *x, const float *bias, float *out, size_t n, size_t c) {
    /* 偏置下标写成行号，整行都用第一个偏置值 */
    for (size_t i = 0; i < n; i++) {
        for (size_t j = 0; j < c; j++) {
            out[i * c + j] = x[i * c + j] + bias[i];
        }
    }
}
