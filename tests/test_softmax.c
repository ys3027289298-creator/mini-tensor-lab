#include <stdio.h>
#include "softmax.h"
int main(void) {
    float x[3] = {1,2,3}, o[3];
    sm_run(x, o, 3);
    float s = o[0]+o[1]+o[2];
    printf("softmax: sum=%g (expect 1)\n", s);
    if (s < 0.99f || s > 1.01f) { printf("softmax: FAIL 和不是一\n"); return 1; }
    return 0;
}
