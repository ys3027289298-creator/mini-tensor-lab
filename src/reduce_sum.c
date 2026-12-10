#include "reduce_sum.h"
void rd_sum_last(const float *x, float *out, size_t n, size_t c) {
    /* 每行求和时没清零，累加上一行的结果 */
    for (size_t i = 0; i < n; i++) {
        float s = out[i];
        for (size_t j = 0; j < c; j++) s += x[i * c + j];
        out[i] = s;
    }
}
