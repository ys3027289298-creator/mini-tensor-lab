#include <stddef.h>
/* 掩码：把 mask 为零的位置清零。 */
void mk_apply(const float *x, const float *mask, float *out, size_t n);
