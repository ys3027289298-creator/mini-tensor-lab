#include <stdio.h>
#include "layernorm.h"
int main(void) {
    float x[6] = {1,2,3, 10,11,12}, o[6];
    ln_run(x, o, 2, 3);
    printf("layernorm: row0 %g %g %g (expect -1 0 1)\n", o[0], o[1], o[2]);
    if (o[0] < -1.1f || o[0] > -0.9f) { printf("layernorm: FAIL 用了全局均值\n"); return 1; }
    return 0;
}
