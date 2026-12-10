#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include "softmax.h"

/* 六条验收标准：
 * 1. 输出之和与 1 的差 <= 0.0001 个百分点（=1e-6）；
 * 2. 每个输出都为正；
 * 3. 输入相差 50 时最大输出 >= 0.99；
 * 4. 全零输入时五个输出彼此相等（各 0.2）；
 * 5. 单行一千列时和与 1 的差 <= 1e-6；
 * 6. 单次计算 <= 40 微秒。
 *
 * 注：输出是 float，1e-6 的和精度要求检查方用 double（或 Kahan/成对）
 * 累加；若按 float 朴素顺序累加，1000 个 0.001f 自身的累加舍入就有
 * 9.3e-6，与 softmax 实现无关。下面把 double 与 Kahan-float 作为硬判据，
 * 朴素 float 顺序和仅打印诊断。 */

#define SUM_TOL 1e-6
#define TIME_LIMIT_US 40.0

static double now_sec(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

/* 用 double 逐元素累加（把 float 输出提升到 double），返回 |sum-1|。 */
static double sum_err_double(const float *o, size_t n) {
    double s = 0.0;
    for (size_t i = 0; i < n; i++) s += (double)o[i];
    return fabs(s - 1.0);
}

/* Kahan 补偿的 float 求和：模拟仔细的检查方。 */
static float sum_err_kahan_float(const float *o, size_t n) {
    float s = 0.0f, c = 0.0f;
    for (size_t i = 0; i < n; i++) {
        float y = o[i] - c;
        float t = s + y;
        c = (t - s) - y;
        s = t;
    }
    return fabsf(s - 1.0f);
}

/* 朴素 float 顺序累加，仅用于诊断调用方求和方式的影响。 */
static float sum_err_float_seq(const float *o, size_t n) {
    float s = 0.0f;
    for (size_t i = 0; i < n; i++) s += o[i];
    return fabsf(s - 1.0f);
}

static int check_positive(const float *o, size_t n, const char *tag) {
    for (size_t i = 0; i < n; i++) {
        if (!(o[i] > 0.0f)) {
            printf("softmax: FAIL [%s] out[%zu]=%g 非正\n", tag, i, o[i]);
            return 1;
        }
    }
    return 0;
}

int main(void) {
    int rc = 0;
    float o[1024];

    /* 标准 3 元素冒烟（原测试场景，错误实现下和为 10.06）。 */
    {
        float x[3] = {1, 2, 3};
        sm_run(x, o, 3);
        float s = o[0] + o[1] + o[2];
        printf("softmax: x={1,2,3} out=%.6g %.6g %.6g sum=%.9g\n", o[0], o[1], o[2], s);
        if (fabsf(s - 1.0f) > SUM_TOL) { printf("softmax: FAIL 三元素和不为一\n"); rc = 1; }
        if (check_positive(o, 3, "x123")) rc = 1;
    }

    /* 标准 4：全零输入，五个输出彼此相等且各为 0.2。 */
    {
        float z[5] = {0, 0, 0, 0, 0};
        sm_run(z, o, 5);
        printf("softmax: zeros out=%.9g %.9g %.9g %.9g %.9g\n", o[0], o[1], o[2], o[3], o[4]);
        for (int i = 1; i < 5; i++) {
            if (o[i] != o[0]) { printf("softmax: FAIL 全零输出不相等\n"); rc = 1; }
        }
        if (fabsf(o[0] - 0.2f) > 1e-7f) { printf("softmax: FAIL 全零输出不是 0.2\n"); rc = 1; }
        {
            double de = sum_err_double(o, 5);
            float ke = sum_err_kahan_float(o, 5);
            float se = sum_err_float_seq(o, 5);
            printf("softmax: zeros sum-err dbl=%.3g kahan=%.3g float-seq(diag)=%.3g\n", de, ke, se);
            if (de > SUM_TOL || ke > SUM_TOL) {
                printf("softmax: FAIL 全零和偏差过大 dbl=%.3g kahan=%.3g\n", de, ke);
                rc = 1;
            }
        }
        if (check_positive(o, 5, "zeros")) rc = 1;
    }

    /* 标准 1：叙事中的采样场景——五个数相近 / 相差较远，正确归一化后和都必须是 1。 */
    {
        float close[5] = {-0.03f, -0.02f, -0.01f, 0.00f, 0.01f};
        float wide[5]  = {-0.50f, -0.25f, 0.00f, 0.25f, 0.50f};
        const char *tags[2] = {"close", "wide"};
        float *xs[2] = {close, wide};
        for (int t = 0; t < 2; t++) {
            sm_run(xs[t], o, 5);
            printf("softmax: %-5s out=%.6g %.6g %.6g %.6g %.6g dsum_err=%.3g kahan=%.3g fseq=%.3g\n",
                   tags[t], o[0], o[1], o[2], o[3], o[4],
                   sum_err_double(o, 5), sum_err_kahan_float(o, 5), sum_err_float_seq(o, 5));
            if (sum_err_double(o, 5) > SUM_TOL || sum_err_kahan_float(o, 5) > SUM_TOL) {
                printf("softmax: FAIL [%s] 和偏离一超过 1e-6\n", tags[t]); rc = 1;
            }
            if (check_positive(o, 5, tags[t])) rc = 1;
        }
    }

    /* 标准 3：输入极差 50，最大输出 >= 0.99，且全部为正。 */
    {
        float g[5] = {0.0f, -12.5f, -25.0f, -37.5f, -50.0f};
        sm_run(g, o, 5);
        float mx = o[0];
        for (int i = 1; i < 5; i++) if (o[i] > mx) mx = o[i];
        printf("softmax: range50(desc) max=%.9g out=%.3g %.3g %.3g %.3g %.3g\n",
               mx, o[0], o[1], o[2], o[3], o[4]);
        if (mx < 0.99f) { printf("softmax: FAIL 极差50时最大输出 %.6g < 0.99\n", mx); rc = 1; }
        if (check_positive(o, 5, "range50-desc")) rc = 1;

        float h[5] = {50.0f, 0.0f, 0.0f, 0.0f, 0.0f};
        sm_run(h, o, 5);
        mx = o[0];
        for (int i = 1; i < 5; i++) if (o[i] > mx) mx = o[i];
        printf("softmax: range50(one-high) max=%.9g min=%.3g\n", mx,
               o[1] < o[0] ? o[1] : o[0]);
        if (mx < 0.99f) { printf("softmax: FAIL 单侧高50时最大输出 %.6g < 0.99\n", mx); rc = 1; }
        if (check_positive(o, 5, "range50-high")) rc = 1;
        if (sum_err_double(o, 5) > SUM_TOL) { printf("softmax: FAIL range50 和偏差\n"); rc = 1; }
    }

    /* 标准 5：单行一千列，和与 1 的差在百万分之一以内。 */
    {
        enum { N = 1000 };
        static float x[N];
        static float y[N];
        for (int i = 0; i < N; i++) x[i] = (float)i * 0.05f - 25.0f; /* 跨度 50 */
        sm_run(x, y, N);
        {
            double de = sum_err_double(y, N);
            float ke = sum_err_kahan_float(y, N);
            float se = sum_err_float_seq(y, N);
            printf("softmax: n=1000 ramp dsum_err=%.3g kahan=%.3g fseq(diag)=%.3g first=%.6g last=%.6g\n",
                   de, ke, se, y[0], y[N - 1]);
            if (de > SUM_TOL || ke > SUM_TOL) {
                printf("softmax: FAIL 一千列 ramp 和偏差 dbl=%.3g kahan=%.3g\n", de, ke); rc = 1;
            }
        }
        if (check_positive(y, N, "n1000-ramp")) rc = 1;

        for (int i = 0; i < N; i++) x[i] = 0.0f;
        sm_run(x, y, N);
        {
            double de = sum_err_double(y, N);
            float ke = sum_err_kahan_float(y, N);
            float se = sum_err_float_seq(y, N);
            printf("softmax: n=1000 zeros dsum_err=%.3g kahan=%.3g fseq(diag)=%.3g y0=%.9g\n",
                   de, ke, se, y[0]);
            if (de > SUM_TOL || ke > SUM_TOL) {
                printf("softmax: FAIL 一千列全零和偏差 dbl=%.3g kahan=%.3g\n", de, ke); rc = 1;
            }
        }
        for (int i = 1; i < N; i++) if (y[i] != y[0]) { printf("softmax: FAIL 千列全零不等\n"); rc = 1; break; }
    }

    /* 随机压力：不同跨度、不同 n，精度与正性都要守住。 */
    {
        unsigned seed = 20261211u;
        for (int t = 0; t < 3000; t++) {
            size_t n = (t % 7 == 0) ? 1000u : 5u;
            static float x[1000];
            static float y[1000];
            float span = (float)(1 << (t % 4)); /* 1,2,4,8 之类的跨度 */
            if (t % 3 == 0) span = 50.0f;
            for (size_t i = 0; i < n; i++) {
                float r = (float)(rand_r(&seed) & 0xffff) / 65535.0f;
                x[i] = (r - 0.5f) * span;
            }
            sm_run(x, y, n);
            if (check_positive(y, n, "random")) rc = 1;
            double tol = (n == 1000) ? SUM_TOL : SUM_TOL;
            if (sum_err_double(y, n) > tol) {
                printf("softmax: FAIL random t=%d n=%zu span=%g dsum_err=%.3g\n",
                       t, n, span, sum_err_double(y, n));
                rc = 1;
                break;
            }
        }
    }

    /* 标准 6：单次 n=5 计算不超过 40 微秒。预热后用整批计时取平均，
       并单独统计单次最大值/分位，排除测量噪声。 */
    {
        float t[5] = {1.0f, 2.0f, 3.0f, 4.0f, 5.0f};
        float to[5];
        for (int i = 0; i < 2000; i++) sm_run(t, to, 5);

        enum { K = 20000 };
        double total = 0.0, worst = 0.0;
        for (int k = 0; k < K; k++) {
            double a = now_sec();
            sm_run(t, to, 5);
            double b = now_sec();
            double us = (b - a) * 1e6;
            total += us;
            if (us > worst) worst = us;
        }
        printf("softmax: timing n=5 avg=%.4f us worst=%.3f us (limit %.0f us)\n",
               total / K, worst, TIME_LIMIT_US);
        if (total / K > TIME_LIMIT_US) { printf("softmax: FAIL 平均耗时超过 40us\n"); rc = 1; }
    }

    if (rc == 0) printf("softmax: ALL SIX CRITERIA PASS\n");
    else printf("softmax: RESULT FAIL\n");
    return rc;
}
