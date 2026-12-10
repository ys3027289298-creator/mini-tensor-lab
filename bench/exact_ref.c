/* 精确求和参考实现（仅用于 bench/check_six.py 的独立交叉验证）。
 * 与生产内核 src/numeric_align.c 是两套独立代码路径：
 *   - 常规指数跨度：16 条 __int128 整数车道 + 精确合并 + 就近偶舍入；
 *   - 极端跨度：8 字（512 位）小端整数累加器；
 *   - NaN/Inf：退回 double 顺序累加。
 * 整数加法无舍入且满足结合/交换律，故输出与输入排列逐位无关。 */
#include "exact_ref.h"

#include <stdint.h>
#include <string.h>

#define EXACT_LANES 16

static double exact_double_sequential(const float *x, size_t n) {
    double s = 0.0;
    for (size_t i = 0; i < n; i++) s += (double)x[i];
    return s;
}

static double exact_limbs_to_double(const uint64_t *L, int nb, int anchor_exp,
                                    int negative) {
    int top = -1;
    for (int i = nb - 1; i >= 0; i--)
        if (L[i] != 0) { top = i; break; }
    if (top < 0) return negative ? -0.0 : 0.0;

    int top_bit = 63 - __builtin_clzll(L[top]);
    int Lpos = top * 64 + top_bit;
    int k = Lpos + anchor_exp;
    int r = Lpos - 52;

    uint64_t D;
    if (r <= 0) {
        D = L[0] << (52 - Lpos);
    } else {
        unsigned w = (unsigned)r >> 6;
        unsigned b = (unsigned)r & 63u;
        uint64_t hi = L[w] >> b;
        if (b != 0 && w + 1 < (unsigned)nb) hi |= L[w + 1] << (64 - b);

        unsigned p = (unsigned)r - 1u;
        unsigned pw = p >> 6, pb = p & 63u;
        int round_bit = (int)((L[pw] >> pb) & 1ULL);
        int sticky = 0;
        for (unsigned i = 0; i < pw && i < (unsigned)nb; i++)
            if (L[i] != 0) { sticky = 1; break; }
        if (!sticky && pb != 0 && (L[pw] & ((1ULL << pb) - 1u)) != 0)
            sticky = 1;

        if (round_bit == 0) D = hi;
        else if (sticky) D = hi + 1;
        else D = (hi & 1ULL) ? hi + 1 : hi;
    }

    if (D == (1ULL << 53)) { D >>= 1; k += 1; }

    uint64_t bits = (uint64_t)(k + 1023) << 52;
    bits |= D - (1ULL << 52);
    if (negative) bits |= 1ULL << 63;

    double out;
    memcpy(&out, &bits, sizeof(out));
    return out;
}

static void exact_acc_add(uint64_t *L, int nb, uint32_t m, int s) {
    unsigned w = (unsigned)s >> 6;
    unsigned b = (unsigned)s & 63u;
    uint64_t low = (uint64_t)m << b;
    uint64_t high = (b != 0) ? (uint64_t)m >> (64 - b) : 0;

    unsigned __int128 t = (unsigned __int128)L[w] + low;
    L[w] = (uint64_t)t;
    uint64_t carry = (uint64_t)(t >> 64);

    unsigned i = w + 1;
    if (i < (unsigned)nb) {
        t = (unsigned __int128)L[i] + high + carry;
        L[i] = (uint64_t)t;
        carry = (uint64_t)(t >> 64);
        i++;
        while (carry != 0 && i < (unsigned)nb) {
            t = (unsigned __int128)L[i] + carry;
            L[i] = (uint64_t)t;
            carry = (uint64_t)(t >> 64);
            i++;
        }
    }
}

static int exact_limbs_sub(const uint64_t *P, const uint64_t *N, uint64_t *D, int nb) {
    int cmp = 0;
    for (int i = nb - 1; i >= 0; i--)
        if (P[i] != N[i]) { cmp = (P[i] > N[i]) ? 1 : -1; break; }
    const uint64_t *Big = cmp >= 0 ? P : N;
    const uint64_t *Sml = cmp >= 0 ? N : P;
    uint64_t borrow = 0;
    for (int i = 0; i < nb; i++) {
        uint64_t d0 = Big[i] - borrow;
        uint64_t b1 = d0 > Big[i];
        uint64_t d1 = d0 - Sml[i];
        uint64_t b2 = d1 > d0;
        D[i] = d1;
        borrow = b1 | b2;
    }
    return cmp < 0;
}

static int decode_f32(uint32_t bits, uint32_t *m, int *e) {
    uint32_t expf = (bits >> 23) & 0xffu;
    uint32_t frac = bits & 0x007fffffu;
    if (expf == 0xffu) return -1;
    if (expf == 0u) {
        if (frac == 0u) return 0;
        *m = frac;
        *e = -149;
        return 1;
    }
    *m = frac | 0x00800000u;
    *e = (int)expf - 150;
    return 1;
}

double na_sum_exact_ref(const float *x, size_t n) {
    if (n == 0 || x == 0) return 0.0;

    int emin = 1000000, emax = -1000000;
    for (size_t i = 0; i < n; i++) {
        uint32_t bits;
        memcpy(&bits, &x[i], sizeof(bits));
        uint32_t m;
        int e;
        int rc = decode_f32(bits, &m, &e);
        if (rc < 0) return exact_double_sequential(x, n);
        if (rc > 0) {
            if (e < emin) emin = e;
            if (e > emax) emax = e;
        }
    }
    if (emax < emin) return 0.0;

    int nbits = 0;
    for (size_t t = n; t != 0; t >>= 1) nbits++;
    int need_bits = (emax - emin) + 24 + nbits;

    if (need_bits <= 120) {
        __int128 lane[EXACT_LANES];
        for (int k = 0; k < EXACT_LANES; k++) lane[k] = 0;
        for (size_t i = 0; i < n; i++) {
            uint32_t bits;
            memcpy(&bits, &x[i], sizeof(bits));
            uint32_t m;
            int e;
            if (decode_f32(bits, &m, &e) <= 0) continue;
            __int128 c = (__int128)m << (e - emin);
            if (bits & 0x80000000u) lane[i & (EXACT_LANES - 1)] -= c;
            else                    lane[i & (EXACT_LANES - 1)] += c;
        }
        __int128 total = 0;
        for (int k = 0; k < EXACT_LANES; k++) total += lane[k];
        int negative = total < 0;
        unsigned __int128 mag = negative ? (unsigned __int128)(-total)
                                         : (unsigned __int128)total;
        uint64_t D[2] = { (uint64_t)mag, (uint64_t)(mag >> 64) };
        return exact_limbs_to_double(D, 2, emin, negative);
    }

    enum { NB = 8 };
    uint64_t P[NB] = {0}, N[NB] = {0};
    for (size_t i = 0; i < n; i++) {
        uint32_t bits;
        memcpy(&bits, &x[i], sizeof(bits));
        uint32_t sign = bits >> 31;
        uint32_t expf = (bits >> 23) & 0xffu;
        uint32_t frac = bits & 0x007fffffu;
        if (expf == 0xffu) return exact_double_sequential(x, n);
        uint32_t m;
        int s;
        if (expf == 0u) {
            if (frac == 0u) continue;
            m = frac;
            s = 0;
        } else {
            m = frac | 0x00800000u;
            s = (int)expf - 1;
        }
        exact_acc_add(sign ? N : P, NB, m, s);
    }
    uint64_t D[NB];
    int neg = exact_limbs_sub(P, N, D, NB);
    return exact_limbs_to_double(D, NB, -149, neg);
}
