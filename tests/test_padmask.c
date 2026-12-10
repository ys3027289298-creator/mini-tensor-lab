#include <stdio.h>
#include "padmask.h"
int main(void) {
    float sc[8];
    int len[2] = {2, 4};
    for (int i = 0; i < 8; i++) sc[i] = 1.0f;
    pm_apply(sc, len, 2, 4, 4);
    printf("padmask: row0 tail %g %g (expect -1e30 -1e30)\n", sc[2], sc[3]);
    printf("padmask: row1 tail %g %g (expect 1 1)\n", sc[6], sc[7]);
    if (sc[2] == 1.0f) { printf("padmask: FAIL 填充位没被掩掉\n"); return 1; }
    return 0;
}
