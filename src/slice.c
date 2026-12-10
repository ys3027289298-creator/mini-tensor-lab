#include "slice.h"
void sl_take(const float *x, float *out, size_t start, size_t len) {
    /* 起点之后少算一个，切片整体错一位 */
    for (size_t i = 0; i < len; i++) out[i] = x[start + i + 1];
}
