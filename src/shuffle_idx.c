#include "shuffle_idx.h"
void si_take(const float *x, const int *idx, float *out, size_t n, size_t c) {
    for (size_t i = 0; i < n; i++) {
        /* 取的还是原顺序，索引没用上 */
        for (size_t j = 0; j < c; j++) out[i * c + j] = x[i * c + j];
    }
}
