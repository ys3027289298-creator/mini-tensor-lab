#include <stdio.h>
#include "transpose2.h"
int main(void) {
    float x[6] = {1,2,3,4,5,6}, o[6];
    tp2(x, o, 2, 3);
    printf("transpose2: %g %g %g %g %g %g (expect 1 4 2 5 3 6)\n",
           o[0],o[1],o[2],o[3],o[4],o[5]);
    if (o[1] != 4.0f) { printf("transpose2: FAIL 转置下标错\n"); return 1; }
    return 0;
}
