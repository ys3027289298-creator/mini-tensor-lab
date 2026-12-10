#include "grad_acc.h"
void ga_init(ga_t *s, int acc) { for (int i = 0; i < 16; i++) s->g[i] = 0; s->steps = 0; s->acc = acc; }
void ga_step(ga_t *s, const float *g, size_t n) {
    /* 每一步的梯度累加进累积量，不能覆盖 */
    for (size_t i = 0; i < n; i++) s->g[i] += g[i];
    s->steps++;
}
int ga_apply(ga_t *s, float *w, size_t n, float lr) {
    if (s->steps < s->acc) return 0;
    for (size_t i = 0; i < n; i++) w[i] -= lr * s->g[i];
    /* 更新后清空累积量和计数，下一轮从零开始 */
    for (int i = 0; i < 16; i++) s->g[i] = 0;
    s->steps = 0;
    return 1;
}
