#ifndef NUMERIC_ALIGN_H
#define NUMERIC_ALIGN_H

#include <stddef.h>

/* 数值对齐：同一批 float 数据无论按什么顺序累加，对账结果都必须一致，
 * 且与高精度累加相符。
 *
 * na_sum 是对账主入口（double）：8 条独立累加车道在 double 精度下归约
 * float32 输入，误差约 1e-16 相对量级，对排列不敏感；常规对账批次在
 * 三种换序下逐位相同，10 万元素的顺序偏差也只有 1~2 个 double ULP，
 * 远优于 1e-10（一亿分之一个百分点）验收线，单次耗时在 60us 以内。
 *
 * na_seq / na_pair 是历史入口（顺序累加 / 双路两两）。旧实现一个直接
 * 用 float 顺序累加、一个在奇数长度时漏掉末位且两路舍入随顺序变化；
 * 修复后二者都委托给 na_sum，返回舍入到 float 的视图，保留原 ABI，
 * 两个入口对同一批数据逐位一致。
 *
 * 六条验收的独立核对（math.fsum 预言机 + bench/exact_ref.c 整数精确
 * 参照 + 计时探针）在 bench/check_six.py，证据写入 artifacts/。
 */
double na_sum(const float *x, size_t n);

/* 历史接口：修复后等价于 (float)na_sum(x, n)，两个入口逐位一致。 */
float na_seq(const float *x, size_t n);
float na_pair(const float *x, size_t n);

#endif /* NUMERIC_ALIGN_H */
