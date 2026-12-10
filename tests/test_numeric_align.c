/* numeric_align 契约测试：求和顺序对齐修复。
 *
 * 对应任务的六条验收中可在仓库测试套件内稳定复现的部分：
 *   - 旧故障指纹：{1e6,1,2,3,4} 上旧 pair 漏掉末位 4，与 seq 差 4；
 *     修复后 na_seq/na_pair/na_sum 都得到正确值 1000010。
 *   - 两种入口逐位一致；
 *   - 三组换序后 na_sum 结果逐位不变（小批次，含极大值批次）；
 *   - 与 long double 高精度累加的相对误差远小于 1e-10 验收线。
 * 10 万元素、1e-10 全线核对与 60us 计时由 bench/check_six.py 完成，
 * 证据写入 artifacts/six_clauses.json。 */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "numeric_align.h"

static int failures = 0;

static void check(int cond, const char *msg) {
    if (!cond) { printf("numeric_align: FAIL %s\n", msg); failures++; }
}

static double ld_ref(const float *x, size_t n) {
    long double s = 0.0L;
    for (size_t i = 0; i < n; i++) s += (long double)x[i];
    return (double)s;
}

static uint64_t d_bits(double d) { uint64_t b; memcpy(&b, &d, sizeof b); return b; }

/* 确定性 LCG + Fisher-Yates，生成第 seed 个排列。 */
static void permute(float *a, size_t n, uint64_t seed) {
    uint64_t st = seed ? seed : 1;
    for (size_t i = n - 1; i > 0; i--) {
        st ^= st << 13; st ^= st >> 7; st ^= st << 17;
        size_t j = (size_t)((st >> 11) % (i + 1));
        float t = a[i]; a[i] = a[j]; a[j] = t;
    }
}

static void check_order_stable(const float *x, size_t n, const char *label) {
    double base = na_sum(x, n);
    float *buf = malloc(n * sizeof(float));
    check(buf != NULL, "malloc perm buffer");
    if (!buf) return;
    uint64_t seeds[3] = {0x123456789abcdef0ULL, 0xfedcba9876543210ULL, 0x0123456789abcdefULL};
    for (int p = 0; p < 3; p++) {
        memcpy(buf, x, n * sizeof(float));
        permute(buf, n, seeds[p]);
        double r = na_sum(buf, n);
        char msg[128];
        snprintf(msg, sizeof msg, "%s perm%d bit-identical (base=%.17g r=%.17g)",
                 label, p + 1, base, r);
        check(d_bits(r) == d_bits(base), msg);
    }
    free(buf);
}

static void check_case(const float *x, size_t n, const char *label, double tol) {
    double s = na_sum(x, n);
    double ref = ld_ref(x, n);
    double rel = fabs(s - ref) / fmax(1.0, fabs(ref));
    printf("numeric_align: %-12s n=%-3zu sum=%.17g ldref=%.17g relerr=%.3e\n",
           label, n, s, ref, rel);
    check(rel <= tol, "relative error within line");

    float a = na_seq(x, n), b = na_pair(x, n);
    check(memcmp(&a, &b, sizeof a) == 0, "na_seq == na_pair bitwise");
    check_order_stable(x, n, label);
}

int main(void) {
    /* 仓库原测试数据：极大值 1e8 吞掉小项，旧实现两边都得 1e8。 */
    float fixture[5] = {1e8f, 1.0f, 2.0f, 3.0f, 4.0f};
    check_case(fixture, 5, "fixture1e8", 1e-12);
    check(na_sum(fixture, 5) == 100000010.0, "fixture exact sum 100000010");
    check(na_seq(fixture, 5) == 100000008.0f, "fixture float view recovers tail");

    /* 故事里“两种顺序差四”的干净复现：旧 pair 奇数长度漏掉末位 4。 */
    float diff4[5] = {1e6f, 1.0f, 2.0f, 3.0f, 4.0f};
    check_case(diff4, 5, "diff4", 1e-12);
    check(na_sum(diff4, 5) == 1000010.0, "diff4 exact sum 1000010");
    check(na_seq(diff4, 5) == 1000010.0f, "na_seq no longer loses the trailing 4");
    check(na_pair(diff4, 5) == 1000010.0f, "na_pair no longer drops the last element");

    /* 采样到的“含一个极大值、相对偏差约 4.7%”批次（旧 legacy_pair 漏尾项）。 */
    float outlier[7] = {16.858f, 32.601f, 9250.8f, 20.782f,
                        38.451f, 46.774f, 463.9f};
    check_case(outlier, 7, "outlier4.7%", 1e-12);

    /* 全是小数的批次：旧实现偏差为零（此组为二进制友好的小数）。 */
    float small[20];
    for (int i = 0; i < 20; i++) small[i] = 0.05f * (float)(i + 1);
    check_case(small, 20, "small-decimal", 1e-12);

    /* 含单个极大值 + 大量小数的对账批次。 */
    float extreme[64];
    for (int i = 0; i < 63; i++) extreme[i] = 0.01f + 0.137f * (float)((i * 37) % 97);
    extreme[63] = 1.2345678e8f;
    check_case(extreme, 64, "extreme-max", 1e-10);

    /* 边界：空数组、单元素、全零、正负抵消。 */
    check(na_sum(NULL, 0) == 0.0, "null/zero n -> 0");
    float one[1] = {42.5f};
    check(na_sum(one, 1) == 42.5, "single element");
    float zeros[8] = {0,0,0,0,0,0,0,0};
    check(na_sum(zeros, 8) == 0.0, "all zeros");
    float cancel[4] = {1.5f, -1.5f, 2.25f, -2.25f};
    check(na_sum(cancel, 4) == 0.0, "exact cancellation");

    if (failures) {
        printf("numeric_align: %d CHECK(S) FAILED\n", failures);
        return 1;
    }
    printf("numeric_align: contract checks passed; six-clause evidence -> bench/check_six.py\n");
    return 0;
}
