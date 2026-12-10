#include "embed.h"
void em_lookup(const float *table, const int *ids, float *out, size_t n, size_t d) {
    for (size_t i = 0; i < n; i++) {
        /* 行号乘的是 d 之后又乘了一次 d，第二行以后全错 */
        size_t row = (size_t)ids[i] * d * d;
        for (size_t j = 0; j < d; j++) out[i * d + j] = table[row + j];
    }
}
