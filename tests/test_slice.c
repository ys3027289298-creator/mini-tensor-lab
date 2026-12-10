#include <stdio.h>
#include "slice.h"
int main(void) {
    float x[6] = {10,20,30,40,50,60}, o[3];
    sl_take(x, o, 1, 3);
    printf("slice: %g %g %g (expect 20 30 40)\n", o[0], o[1], o[2]);
    if (o[0] != 20.0f) { printf("slice: FAIL 切片错一位\n"); return 1; }
    return 0;
}
