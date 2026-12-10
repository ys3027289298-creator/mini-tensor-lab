#include "softmax.h"
#include <math.h>

/* 软最大（数值稳定的 softmax）：
 * 先减去最大值再取指数，避免大输入 exp 溢出；
 * 分母是全部指数之和 s（不是元素个数 n），
 * 因此输出严格归一化、之和为 1。
 * 指数与求和用 double 完成，写回 float，
 * 保证 n 较大（如单行一千列）时求和误差仍在百万分之一以内。 */
void sm_run(const float *x, float *out, size_t n) {
    if (n == 0) return;

    float mx = x[0];
    for (size_t i = 1; i < n; i++) {
        if (x[i] > mx) mx = x[i];
    }

    double s = 0.0;
    for (size_t i = 0; i < n; i++) {
        s += exp((double)x[i] - (double)mx);
    }

    for (size_t i = 0; i < n; i++) {
        double e = exp((double)x[i] - (double)mx);
        out[i] = (float)(e / s);
    }
}
