#ifndef EXACT_REF_H
#define EXACT_REF_H
#include <stddef.h>

/* 独立的精确求和参考实现（验证用，不参与生产 API）：
 * float32 -> 精确整数系数 -> 多字/多车道整数累加 -> 一次正确舍入到 double。
 * 结果与遍历顺序无关，用于交叉验证生产内核和 Python math.fsum 预言机。 */
double na_sum_exact_ref(const float *x, size_t n);

#endif
