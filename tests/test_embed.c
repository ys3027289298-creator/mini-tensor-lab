#include <stdio.h>
#include "embed.h"
int main(void) {
    float t[6] = {100,101, 200,201, 300,301};
    int ids[2] = {2, 1};
    float o[4];
    em_lookup(t, ids, o, 2, 2);
    printf("embed: %g %g %g %g (expect 300 301 200 201)\n", o[0],o[1],o[2],o[3]);
    if (o[0] != 300.0f) { printf("embed: FAIL 行号算错\n"); return 1; }
    return 0;
}
