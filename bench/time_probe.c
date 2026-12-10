/* 单次求和计时探针：读取原生 float32 二进制文件，调用正式实现 na_sum，
 * 用 clock_gettime 逐次测量“一次调用”的耗时分布。
 * 用法: time_probe <label> <file.f32> [label file ...]
 * 输出每行一条 TIME_PROBE 记录（ns）。 */
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <time.h>
#include <math.h>
#include "numeric_align.h"

static long ns_now(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000000000L + ts.tv_nsec;
}

static int cmp_long(const void *a, const void *b) {
    long x = *(const long *)a, y = *(const long *)b;
    return (x > y) - (x < y);
}

static int probe_file(const char *label, const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) { fprintf(stderr, "cannot open %s: %s\n", path, strerror(errno)); return 1; }
    fseek(f, 0, SEEK_END);
    long bytes = ftell(f);
    fseek(f, 0, SEEK_SET);
    size_t n = (size_t)bytes / sizeof(float);
    float *x = malloc((n + 1) * sizeof(float));
    if (fread(x, sizeof(float), n, f) != n) { fprintf(stderr, "short read\n"); return 1; }
    fclose(f);

    /* 预热 + 防优化沉淀 */
    volatile double sink = 0.0;
    for (int w = 0; w < 300; w++) sink += na_sum(x, n);

    enum { SAMPLES = 2001 };
    long *ts = malloc(SAMPLES * sizeof(long));
    for (int i = 0; i < SAMPLES; i++) {
        long t0 = ns_now();
        sink += na_sum(x, n);
        long t1 = ns_now();
        ts[i] = t1 - t0;
    }
    qsort(ts, SAMPLES, sizeof(long), cmp_long);
    long mn = ts[0], med = ts[SAMPLES / 2], p99 = ts[(SAMPLES * 99) / 100], mx = ts[SAMPLES - 1];

    /* 批量摊薄测量：1000 次连续调用的总耗时 / 1000（含循环，不含逐次时钟） */
    enum { BATCH = 1000 };
    long t0 = ns_now();
    for (int i = 0; i < BATCH; i++) sink += na_sum(x, n);
    long batch_ns = ns_now() - t0;
    long per_call = batch_ns / BATCH;

    double r = na_sum(x, n);
    printf("TIME_PROBE label=%s n=%zu min_ns=%ld med_ns=%ld p99_ns=%ld max_ns=%ld "
           "batch_per_call_ns=%ld sum=%.17g sink=%g\n",
           label, n, mn, med, p99, mx, per_call, r, (double)sink);
    free(ts);
    free(x);
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 3 || (argc - 1) % 2 != 0) {
        fprintf(stderr, "usage: %s <label> <file.f32> [label file ...]\n", argv[0]);
        return 2;
    }
    int rc = 0;
    for (int i = 1; i < argc; i += 2) rc |= probe_file(argv[i], argv[i + 1]);
    return rc;
}
