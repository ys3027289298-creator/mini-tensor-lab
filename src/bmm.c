#include "bmm.h"
void bmm_run(const float *a, const float *b, float *c, size_t batch, size_t n) {
    for (size_t k = 0; k < batch; k++) {
        for (size_t i = 0; i < n; i++) {
            for (size_t j = 0; j < n; j++) {
                float s = 0;
                for (size_t t = 0; t < n; t++)
                    /* 第二块的下标没加 batch 偏移，每批都用第一批 */
                    s += a[k*n*n + i*n + t] * b[i*n + t];
                c[k*n*n + i*n + j] = s;
            }
        }
    }
}
