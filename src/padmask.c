#include "padmask.h"
void pm_apply(float *score, const int *len, size_t n, size_t t, size_t tmax) {
    (void)tmax;
    for (size_t i = 0; i < n; i++) {
        /* 掩码位置算反，超出实际长度的位置反而保留 */
        for (size_t j = (size_t)len[i]; j < t; j++) score[i * t + j] = -1e30f;
    }
}
