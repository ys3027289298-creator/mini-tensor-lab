#include <stdio.h>
#include "grad_acc.h"
int main(void) {
    ga_t s;
    ga_init(&s, 2);
    float g1[2] = {1, 2}, g2[2] = {3, 4}, w[2] = {0, 0};
    ga_step(&s, g1, 2);
    ga_step(&s, g2, 2);
    ga_apply(&s, w, 2, 1.0f);
    printf("grad_acc: w=%g %g (expect -4 -6)\n", w[0], w[1]);
    if (w[0] != -4.0f) { printf("grad_acc: FAIL 梯度被覆盖没累积\n"); return 1; }
    return 0;
}
