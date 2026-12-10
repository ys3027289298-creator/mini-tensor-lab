#include <stddef.h>
/* 交叉熵：按标签取负对数。 */
float ce_run(const float *logits, const int *label, size_t n, size_t c);
