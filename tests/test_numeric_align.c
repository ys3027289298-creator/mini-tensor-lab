#include <stdio.h>
#include "numeric_align.h"
int main(void) {
    float x[5] = {1e8f, 1.0f, 2.0f, 3.0f, 4.0f};
    float a = na_seq(x, 5), b = na_pair(x, 5);
    printf("numeric_align: seq=%g pair=%g (expect differ by 4)\n", a, b);
    if (a == b) { printf("numeric_align: FAIL 漏了元素反而相等\n"); return 1; }
    return 0;
}
