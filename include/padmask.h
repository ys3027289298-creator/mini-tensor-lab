#include <stddef.h>
/* 填充掩码：把填充位的注意力权重置负无穷。 */
void pm_apply(float *score, const int *len, size_t n, size_t t, size_t tmax);
