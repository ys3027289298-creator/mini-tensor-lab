#include <stdio.h>
#include "normalize.h"
int main(void) {
    float x[4] = {1,2,3,4}, o[4];
    nm_run(x, o, 4);
    printf("normalize: %g %g %g %g (expect about -1.34 -0.45 0.45 1.34)\n",
           o[0],o[1],o[2],o[3]);
    if (o[0] < -2.0f || o[0] > -1.0f) { printf("normalize: FAIL 除的是方差不是标准差\n"); return 1; }
    return 0;
}
