#include <stdio.h>
#include "crossentropy.h"
int main(void) {
    float lg[3] = {1,2,3};
    int lb[1] = {2};
    float v = ce_run(lg, lb, 1, 3);
    printf("crossentropy: %g (expect about 0.407)\n", v);
    if (v < 0.3f || v > 0.5f) { printf("crossentropy: FAIL 没减 max\n"); return 1; }
    return 0;
}
