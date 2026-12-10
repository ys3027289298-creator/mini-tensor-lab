#include <stdio.h>
#include "concat.h"
int main(void) {
    float a[4] = {1,2,3,4}, b[2] = {9,8}, o[6];
    cc_last(a, b, o, 2, 2, 1);
    printf("concat: %g %g %g %g %g %g (expect 1 2 9 3 4 8)\n",
           o[0],o[1],o[2],o[3],o[4],o[5]);
    if (o[2] != 9.0f || o[3] != 3.0f) { printf("concat: FAIL 拼接错位\n"); return 1; }
    return 0;
}
