#include "numeric_align.h"
float na_seq(const float *x, size_t n) {
    float s = 0;
    for (size_t i = 0; i < n; i++) s += x[i];
    return s;
}
float na_pair(const float *x, size_t n) {
    /* 两两相加时第二路从 1 开始，漏掉第一个元素 */
    float a = 0, b = 0;
    for (size_t i = 0; i + 1 < n; i += 2) { a += x[i]; b += x[i+1]; }
    return a + b;
}
