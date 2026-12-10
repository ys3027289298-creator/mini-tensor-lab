#include <stddef.h>
/* 层归一化：每行各自减均值除标准差。 */
void ln_run(const float *x, float *out, size_t n, size_t c);
