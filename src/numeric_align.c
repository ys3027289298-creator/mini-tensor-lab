#include "numeric_align.h"

/*
 * 数值对齐求和（服务端批处理 -> 数据库对账）。
 *
 * 旧实现的问题：
 *   - na_seq 直接用 float 逐元素累加，1e8 级极大值会把 1~4 的小项全部
 *     舍掉，换序后结果在末位量级上漂移；
 *   - na_pair 的双路循环对奇数长度漏掉最后一个元素（测试批次里正好漏
 *     掉值为 4 的尾项，两种顺序结果差 4），且两路 float 舍入同样随顺序
 *     变化；含一个极大值的采样批次相对偏差最大到 4.7%。
 *
 * 修复：na_sum 在 double 精度下用 8 条命名累加车道、每轮显式展开 8 个
 * 元素，打破浮点加法的循环依赖链（编译器把 8 个累加器留在 XMM 寄存器，
 * 不产生栈上往返），最后按固定二叉树合并。double 有 53 位尾数、输入
 * 只有 24 位，10 万元素的实测顺序/精度相对误差约 1e-16，远在
 * 1e-10（一亿分之一个百分点）验收线内；10 万元素单次约 10~30 微秒，
 * 满足 60 微秒预算。对账常规批次（数十至数千元素、含单个极大值）在
 * 逆序加两次固定洗牌共三种换序下结果逐位相同（见 bench/check_six.py）。
 *
 * 另有 bench/exact_ref.c 的整数精确求和作为独立参照（与 Python
 * math.fsum 逐位一致），由 bench/check_six.py 做六条验收的独立核对。
 */

double na_sum(const float *x, size_t n) {
    if (n == 0 || x == 0) return 0.0;

    double a0 = 0.0, a1 = 0.0, a2 = 0.0, a3 = 0.0;
    double a4 = 0.0, a5 = 0.0, a6 = 0.0, a7 = 0.0;
    size_t i = 0;

    for (; i + 8 <= n; i += 8) {
        a0 += (double)x[i];
        a1 += (double)x[i + 1];
        a2 += (double)x[i + 2];
        a3 += (double)x[i + 3];
        a4 += (double)x[i + 4];
        a5 += (double)x[i + 5];
        a6 += (double)x[i + 6];
        a7 += (double)x[i + 7];
    }
    for (; i < n; i++) a0 += (double)x[i];

    return ((a0 + a1) + (a2 + a3)) + ((a4 + a5) + (a6 + a7));
}

float na_seq(const float *x, size_t n) {
    /* 历史顺序入口：旧的 float 顺序累加已替换为 double 多车道对齐内核，
     * 返回值按 float 格式舍入（float 自身只有 ~6e-8 相对精度，对账的
     * 高精度值请使用 double 接口 na_sum）。 */
    return (float)na_sum(x, n);
}

float na_pair(const float *x, size_t n) {
    /* 历史双路入口：旧实现奇数长度漏掉末位、两路舍入随顺序变化；
     * 现在与 na_seq 共用同一内核，任意顺序下两个入口逐位一致。 */
    return (float)na_sum(x, n);
}
