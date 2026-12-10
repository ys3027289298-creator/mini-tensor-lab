#include <stdio.h>
#include "dropout.h"
int main(void) {
    float x[4] = {1,1,1,1}, o[4];
    dr_run(x, o, 4, 0.5f, 7u);
    float s = 0;
    for (int i = 0; i < 4; i++) s += o[i];
    printf("dropout: sum=%g (expect around 4, scaled)\n", s);
    if (s > 3.9f) { printf("dropout: FAIL 没按 1/(1-p) 放大\n"); return 1; }
    return 0;
}
