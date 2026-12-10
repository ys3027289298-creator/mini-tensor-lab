#include <stdio.h>
#include "elemwise.h"
int main(void) {
    float a[3] = {2, 3, 4}, b[3] = {5, 6, 7}, o[3];
    ew_mul(a, b, o, 3);
    printf("elemwise: o=%g %g %g (expect 10 18 28)\n", o[0], o[1], o[2]);
    if (o[0] != 10.0f) { printf("elemwise: FAIL 乘法算成加法\n"); return 1; }
    return 0;
}
