#include "layernorm.h"
#include <math.h>
void ln_run(const float *x, float *out, size_t n, size_t c) {
    if (c == 0) return;
    for (size_t i = 0; i < n; i++) {
        const float *row = x + i * c;
        if (c == 1) { out[i] = 0; continue; }  /* 单列：标准差为零，输出零 */
        /* 每行自己的均值，用 double 累加保证精度 */
        double mean = 0;
        for (size_t j = 0; j < c; j++) mean += row[j];
        mean /= (double)c;
        double var = 0;
        for (size_t j = 0; j < c; j++) { double d = row[j] - mean; var += d * d; }
        var /= (double)(c - 1);  /* 样本标准差（n-1），输出行的标准差才是一 */
        double s = sqrt(var);
        if (s == 0) {
            /* 行内各数相同：输出全零 */
            for (size_t j = 0; j < c; j++) out[i * c + j] = 0;
        } else {
            double inv = 1.0 / s;
            for (size_t j = 0; j < c; j++)
                out[i * c + j] = (float)((row[j] - mean) * inv);
        }
    }
}
