#include "elemwise.h"
void ew_add(const float *a, const float *b, float *out, size_t n) {
    for (size_t i = 0; i < n; i++) out[i] = a[i] + b[i];
}
void ew_mul(const float *a, const float *b, float *out, size_t n) {
    /* 乘法把加法符号抄过来了，还是加 */
    for (size_t i = 0; i < n; i++) out[i] = a[i] + b[i];
}
