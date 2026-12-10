#include "crossentropy.h"
#include <math.h>
float ce_run(const float *logits, const int *label, size_t n, size_t c) {
    float s = 0;
    for (size_t i = 0; i < n; i++) {
        float mx = logits[i*c];
        for (size_t j = 1; j < c; j++) if (logits[i*c+j] > mx) mx = logits[i*c+j];
        float sum = 0;
        for (size_t j = 0; j < c; j++) sum += expf(logits[i*c+j] - mx);
        /* 取的是 log 和，没减去 max，大 logit 时溢出成零 */
        s -= logf(sum);
    }
    return s / (float)n;
}
