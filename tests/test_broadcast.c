#include <stdio.h>
#include "broadcast.h"
int main(void) {
    float x[6] = {1,2,3,4,5,6}, b[3] = {10,20,30}, o[6];
    bc_add_bias(x, b, o, 2, 3);
    printf("broadcast: %g %g %g %g %g %g (expect 11 22 33 14 25 36)\n",
           o[0],o[1],o[2],o[3],o[4],o[5]);
    if (o[1] != 22.0f) { printf("broadcast: FAIL 偏置没按列广播\n"); return 1; }
    return 0;
}
