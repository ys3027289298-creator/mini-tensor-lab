#include "legacy_sum.h"

/* 以下两个函数体逐字复制自修复前的 src/numeric_align.c（提交 f069efa），
 * 仅将符号改名为 legacy_*，供 bench/check_six.py 复现采样到的故障指纹。 */

float legacy_seq(const float *x, size_t n) {
    float s = 0;
    for (size_t i = 0; i < n; i++) s += x[i];
    return s;
}

float legacy_pair(const float *x, size_t n) {
    /* 两两相加时第二路从 1 开始，漏掉第一个元素 */
    float a = 0, b = 0;
    for (size_t i = 0; i + 1 < n; i += 2) { a += x[i]; b += x[i+1]; }
    return a + b;
}
