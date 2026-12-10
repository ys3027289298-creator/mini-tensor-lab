#include <stddef.h>
/* 嵌入查表：按 id 取行。 */
void em_lookup(const float *table, const int *ids, float *out, size_t n, size_t d);
