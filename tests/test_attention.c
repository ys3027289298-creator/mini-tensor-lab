#include <stdio.h>
#include <math.h>
#include "attention.h"
int main(void) {
    float q[4] = {1,1,1,1}, k[4] = {1,1,1,1}, o[2];
    at_scores(q, k, o, 2, 2);
    printf("attention: %g %g (expect %g)\n", o[0], o[1], 2.0/sqrt(2.0));
    if (o[0] > 1.5f) { printf("attention: FAIL 缩放用了 d 不是 sqrt(d)\n"); return 1; }
    return 0;
}
