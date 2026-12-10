#include <stddef.h>
/* 注意力权重：缩放点积之后归一。 */
void at_scores(const float *q, const float *k, float *out, size_t n, size_t d);
