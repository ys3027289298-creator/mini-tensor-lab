#include <stdio.h>
#include "bmm.h"
int main(void) {
    float a[8] = {1,0,0,1, 2,0,0,2};
    float b[8] = {1,0,0,1, 3,0,0,3};
    float c[8];
    bmm_run(a, b, c, 2, 2);
    printf("bmm: batch1 c[0]=%g (expect 6)\n", c[4]);
    if (c[4] != 6.0f) { printf("bmm: FAIL 第二批用了第一批的 b\n"); return 1; }
    return 0;
}
