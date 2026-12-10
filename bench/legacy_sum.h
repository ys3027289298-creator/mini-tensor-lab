#ifndef LEGACY_SUM_H
#define LEGACY_SUM_H
#include <stddef.h>

/* 修复前 src/numeric_align.c 中的两个历史实现，原样保留用于故障复现与
 * 前后对比（仅把符号改名为 legacy_*，函数体与提交 f069efa 完全一致）。 */
float legacy_seq(const float *x, size_t n);
float legacy_pair(const float *x, size_t n);

#endif
