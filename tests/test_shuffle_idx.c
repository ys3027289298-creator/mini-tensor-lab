#include <stdio.h>
#include "shuffle_idx.h"
int main(void) {
    float x[6] = {10,11,20,21,30,31};
    int idx[3] = {2, 0, 1};
    float o[6];
    si_take(x, idx, o, 3, 2);
    printf("shuffle_idx: %g %g (expect 30 31)\n", o[0], o[1]);
    if (o[0] != 30.0f) { printf("shuffle_idx: FAIL 索引没用上\n"); return 1; }
    return 0;
}
