#include "transpose2.h"
void tp2(const float *x, float *out, size_t r, size_t c) {
    /* 转置时行列写反，输出的下标越界 */
    for (size_t i = 0; i < r; i++)
        for (size_t j = 0; j < c; j++)
            out[i * r + j] = x[i * c + j];
}
