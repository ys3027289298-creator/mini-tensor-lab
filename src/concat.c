#include "concat.h"
void cc_last(const float *a, const float *b, float *out, size_t n, size_t ca, size_t cb) {
    for (size_t i = 0; i < n; i++) {
        for (size_t j = 0; j < ca; j++) out[i * (ca + cb) + j] = a[i * ca + j];
        /* 第二段下标用了 ca 而不是 ca+cb，后一段错位 */
        for (size_t j = 0; j < cb; j++) out[i * ca + ca + j] = b[i * cb + j];
    }
}
