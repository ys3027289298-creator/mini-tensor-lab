#include "crossentropy.h"
#include <math.h>
float ce_run(const float *logits, const int *label, size_t n, size_t c) {
    double s = 0;
    for (size_t i = 0; i < n; i++) {
        const float *row = logits + i*c;
        float mx = row[0];
        for (size_t j = 1; j < c; j++) if (row[j] > mx) mx = row[j];
        double sum = 0;
        for (size_t j = 0; j < c; j++) sum += exp((double)row[j] - (double)mx);
        /* logsumexp 减标签 logit：mx + log(sum) - x[label] */
        s += (double)mx + log(sum) - (double)row[label[i]];
    }
    return (float)(s / (double)n);
}
