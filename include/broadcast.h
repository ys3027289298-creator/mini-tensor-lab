#include <stddef.h>
/* 广播：把 (1,C) 的偏置加到 (N,C) 上。 */
void bc_add_bias(const float *x, const float *bias, float *out, size_t n, size_t c);
