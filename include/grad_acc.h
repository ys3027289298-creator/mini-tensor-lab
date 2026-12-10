#include <stddef.h>
/* 梯度累积：多步之后才更新。 */
typedef struct { float g[16]; int steps; int acc; } ga_t;
void ga_init(ga_t *s, int acc);
void ga_step(ga_t *s, const float *g, size_t n);
int  ga_apply(ga_t *s, float *w, size_t n, float lr);
