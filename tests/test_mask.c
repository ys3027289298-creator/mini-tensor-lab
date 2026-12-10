#include <stdio.h>
#include "mask.h"
int main(void) {
    float x[4] = {1,2,3,4}, m[4] = {1,0,1,0}, o[4];
    mk_apply(x, m, o, 4);
    printf("mask: %g %g %g %g (expect 1 0 3 0)\n", o[0],o[1],o[2],o[3]);
    if (o[1] != 0.0f || o[0] != 1.0f) { printf("mask: FAIL 掩码判反\n"); return 1; }
    return 0;
}
