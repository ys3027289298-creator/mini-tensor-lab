#include <stdio.h>
#include <string.h>
#include "pad.h"
int main(void) {
    float x[2] = {7, 8}, o[6];
    memset(o, 0xFF, sizeof o);
    pd_right(x, o, 1, 2, 2);
    printf("pad: %g %g %g %g (expect 7 8 0 0)\n", o[0], o[1], o[2], o[3]);
    if (o[2] != 0.0f) { printf("pad: FAIL 补零段没写\n"); return 1; }
    return 0;
}
