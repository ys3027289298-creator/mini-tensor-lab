#include <stddef.h>
/* 数值对齐：两种求和顺序的结果要一致。 */
float na_seq(const float *x, size_t n);
float na_pair(const float *x, size_t n);
