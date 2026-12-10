#include <stdio.h>
#include <string.h>
#include "reduce_sum.h"
int main(void) {
    float x[6] = {1,2,3,4,5,6}, o[2];
    memset(o, 0, sizeof o);
    rd_sum_last(x, o, 2, 3);
    printf("reduce_sum: %g %g (expect 6 15)\n", o[0], o[1]);
    if (o[1] != 15.0f) { printf("reduce_sum: FAIL 累加上一行\n"); return 1; }
    return 0;
}
