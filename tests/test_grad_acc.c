#include <stdio.h>
#include <math.h>
#include <time.h>
#include "grad_acc.h"

/* 累积 acc 次、每次同样的梯度 g，检查权重减量相对误差（百分点） */
static double acc_error_pct(int acc, float gv, float lr) {
    ga_t s;
    ga_init(&s, acc);
    float g[1] = {gv}, w[1] = {0.0f};
    for (int k = 0; k < acc; k++) {
        ga_step(&s, g, 1);
        ga_apply(&s, w, 1, lr);
    }
    float expect = -lr * gv * acc;
    return fabs((w[0] - expect) / expect) * 100.0;
}

int main(void) {
    int fail = 0;

    /* 标准一/五：累积 1/2/4/10 次，权重误差不超过 0.001 个百分点 */
    int accs[] = {1, 2, 4, 10};
    for (size_t k = 0; k < sizeof(accs) / sizeof(accs[0]); k++) {
        int acc = accs[k];
        double err = acc_error_pct(acc, 0.5f, 0.1f);
        printf("grad_acc: acc=%d 误差=%.6f 个百分点\n", acc, err);
        if (err > 0.001) { printf("grad_acc: FAIL 标准一/五 acc=%d 误差超标\n", acc); fail = 1; }
    }

    /* 原有回归：两步不同梯度必须全部进入累积量（标准四） */
    ga_t s;
    ga_init(&s, 2);
    float g1[2] = {1, 2}, g2[2] = {3, 4}, w[2] = {0, 0};
    ga_step(&s, g1, 2);
    ga_step(&s, g2, 2);
    ga_apply(&s, w, 2, 1.0f);
    printf("grad_acc: w=%g %g (expect -4 -6)\n", w[0], w[1]);
    if (w[0] != -4.0f || w[1] != -6.0f) { printf("grad_acc: FAIL 中间梯度没进入累积量\n"); fail = 1; }

    /* 标准二：累积三次的减量 == 累积一次（同样三份梯度，分三次即时更新） */
    ga_t a3, a1;
    ga_init(&a3, 3);
    ga_init(&a1, 1);
    float h1[2] = {0.7f, -1.3f}, h2[2] = {2.1f, 0.4f}, h3[2] = {-0.5f, 1.8f};
    float w3[2] = {0, 0}, w1[2] = {0, 0};
    ga_step(&a3, h1, 2); ga_step(&a3, h2, 2); ga_step(&a3, h3, 2);
    ga_apply(&a3, w3, 2, 0.2f);
    ga_step(&a1, h1, 2); ga_apply(&a1, w1, 2, 0.2f);
    ga_step(&a1, h2, 2); ga_apply(&a1, w1, 2, 0.2f);
    ga_step(&a1, h3, 2); ga_apply(&a1, w1, 2, 0.2f);
    printf("grad_acc: 累积三次减量=%g %g, 累积一次减量=%g %g\n",
           -w3[0], -w3[1], -w1[0], -w1[1]);
    if (fabs(w3[0] - w1[0]) > 1e-6 || fabs(w3[1] - w1[1]) > 1e-6) {
        printf("grad_acc: FAIL 标准二 累积三次与累积一次减量不一致（累积量未清空）\n");
        fail = 1;
    }

    /* 标准三：累积完成后计数回到零，且未满 acc 次不更新 */
    ga_t c;
    ga_init(&c, 2);
    float cg[1] = {1.0f}, cw[1] = {0.0f};
    ga_step(&c, cg, 1);
    if (ga_apply(&c, cw, 1, 1.0f) != 0 || cw[0] != 0.0f) {
        printf("grad_acc: FAIL 标准三 未满累积步数不应更新\n"); fail = 1;
    }
    ga_step(&c, cg, 1);
    if (ga_apply(&c, cw, 1, 1.0f) != 1 || c.steps != 0 || cw[0] != -2.0f) {
        printf("grad_acc: FAIL 标准三 更新后计数未归零或减量错误\n"); fail = 1;
    }
    /* 归零后重新累积两步，结果应与首轮一致，验证累积量也被清空 */
    ga_step(&c, cg, 1);
    ga_step(&c, cg, 1);
    ga_apply(&c, cw, 1, 1.0f);
    if (c.steps != 0 || cw[0] != -4.0f) {
        printf("grad_acc: FAIL 标准三 第二轮累积混入旧梯度\n"); fail = 1;
    }

    /* 标准六：单次更新耗时不超过 80 微秒（取多轮平均，避免调度噪声） */
    ga_t t;
    ga_init(&t, 1);
    float tg[16], tw[16];
    for (int i = 0; i < 16; i++) { tg[i] = 0.01f * (i + 1); tw[i] = 1.0f; }
    const int rounds = 100000;
    struct timespec t0, t1;
    clock_gettime(CLOCK_MONOTONIC, &t0);
    for (int r = 0; r < rounds; r++) {
        ga_step(&t, tg, 16);
        ga_apply(&t, tw, 16, 0.01f);
    }
    clock_gettime(CLOCK_MONOTONIC, &t1);
    double us = ((t1.tv_sec - t0.tv_sec) * 1e6 + (t1.tv_nsec - t0.tv_nsec) / 1e3) / rounds;
    printf("grad_acc: 单次 step+apply 平均耗时=%.3f 微秒\n", us);
    if (us > 80.0) { printf("grad_acc: FAIL 标准六 单次更新超过 80 微秒\n"); fail = 1; }

    if (fail) return 1;
    printf("grad_acc: PASS 六条标准全部满足\n");
    return 0;
}
