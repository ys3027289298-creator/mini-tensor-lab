#include "mask.h"
void mk_apply(const float *x, const float *mask, float *out, size_t n) {
    for (size_t i = 0; i < n; i++) {
        /* 掩码判反了，为零的留下、非零的清掉 */
        out[i] = (mask[i] == 0.0f) ? x[i] : 0.0f;
    }
}
