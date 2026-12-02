/* sh4_fpu_host.h (the port's): the SH-4's FPU as the arcade's game runs it, for the host's C. The game's FPSCR is
   0x00040000: round to nearest, denormals flushed (DN = 1). Two parts:
     ika_fpu_init()   the host's FPU set the same at the port's start: FTZ and DAZ on x86 (MXCSR bits 15 and 6), FZ
                      on ARM (FPSCR bit 24; the VFP's flush covers inputs and results both)
     ika_fipr, ika_ftrv, ika_fsca, ika_fsrra   FIPR, FTRV, FSCA and FSRRA, bit-exact, through the model in
                      third_party/sh4_fpu/sh4_fpu_approx.h (kept unchanged); every place the host's C computes them
                      includes this header and calls these (match/src/nj_matrix.c, port/host/lib.c)
   Operands are floats or the angle's integer, as the instruction takes them: FPUL's low 16 bits for FSCA. */
#ifndef SH4_FPU_HOST_H
#define SH4_FPU_HOST_H

#include <math.h>
#include "../../third_party/sh4_fpu/sh4_fpu_approx.h"

#if defined(__SSE__) || defined(__x86_64__) || defined(__i386__)
#include <xmmintrin.h>
#endif

/* IKA_FPU_PLAIN=1 (a measurement, off by default): FIPR, FTRV and FSRRA as the host's own float maths (each product
   exact in double, one rounding; 1/sqrtf), not the SH-4's bits: how fast the port runs without the model's cost */
extern int ika_fpu_plain;
static inline void ika_fpu_init(void)
{
#if defined(__SSE__) || defined(__x86_64__)
    _mm_setcsr(_mm_getcsr() | 0x8040u);                 /* FTZ | DAZ; rounding stays nearest */
#elif defined(__arm__)
    unsigned fpscr;
    __asm__ volatile("vmrs %0, fpscr" : "=r"(fpscr));
    fpscr |= 1u << 24;                                  /* FZ */
    __asm__ volatile("vmsr fpscr, %0" : : "r"(fpscr));
#elif defined(__aarch64__)
    unsigned long fpcr;
    __asm__ volatile("mrs %0, fpcr" : "=r"(fpcr));
    fpcr |= 1ul << 24;
    __asm__ volatile("msr fpcr, %0" : : "r"(fpcr));
#endif
}

/* The model's FIPR/FTRV inner product (third_party/sh4_fpu: sh4_fipr__dot with round to nearest, DN = 1; value only),
   faster and with the same bits. The model's cost is its Booth multiplier (sh4_fpu__arr) done row by row on 64-bit
   numbers; here, for the positive 24-bit mantissas (hidden bit set) the same sum is  rec*mul - N - L  (+-65536):
   the rows add up to the exact product less, for each negative row, 4^k (N), and each row's value below bit 16 (L),
   all of which 32-bit arithmetic gives from the rows' low bits. make fpucheck compares it with the model. */
static inline uint32_t ika_fpu__arr(uint32_t rec, uint32_t mul)
{
    /* the nine digits of rec's low 18 bits (digit k from bits 2k-1, 2k, 2k+1: d = b0 + b1 - 2 b2, negative when it is
       -1 or -2, the table's index w & 7 with w = bits shifted up one), each row d * mul - (d < 0) at 4^k. Row k's value
       in the full sum is v_k 4^k with v_k = d * mul - (d < 0): the sum of the rows less the low 16 bits of each (the
       bits 0..15 of the products are cut) is s * mul - N - 2^16 H, H = sum over k of floor(v_k 4^k / 2^16) = v_k >> (16 - 2k),
       s the digits' value (rec's low 18 bits, signed) and N the sum of 4^k over the negative digits; bit 15 of rows 0..2
       and the parity of bit 16 of rows 6..8 are bits of the v_k (bits 15 - 2k and 16 - 2k). So the rounded product is
       ((rec - s) * mul + 2^16 (H + c) + 2^19) >> 20 with c = [bit 15 count >= 2] - [parity]. Equal to the rows' sum
       of the model's Booth array (fipr: make fpucheck compares it with the model, and the ports' old form by bits). */
    static const int32_t dtab[8] = { 0, 1, 1, 2, -2, -1, -1, 0 };
    static const int32_t ntab[8] = { 0, 0, 0, 0, 1, 1, 1, 0 };
    uint32_t w = (rec & 0x3ffffu) << 1;
    int32_t m = (int32_t)mul, v, H, c15 = 0, p16 = 0, s;
    int64_t T;
    v = dtab[w & 7u] * m - ntab[w & 7u];
    H = v >> 16;
    c15 += v >> 15 & 1;
    v = dtab[w >> 2 & 7u] * m - ntab[w >> 2 & 7u];
    H += v >> 14;
    c15 += v >> 13 & 1;
    v = dtab[w >> 4 & 7u] * m - ntab[w >> 4 & 7u];
    H += v >> 12;
    c15 += v >> 11 & 1;
    v = dtab[w >> 6 & 7u] * m - ntab[w >> 6 & 7u];
    H += v >> 10;
    v = dtab[w >> 8 & 7u] * m - ntab[w >> 8 & 7u];
    H += v >> 8;
    v = dtab[w >> 10 & 7u] * m - ntab[w >> 10 & 7u];
    H += v >> 6;
    v = dtab[w >> 12 & 7u] * m - ntab[w >> 12 & 7u];
    H += v >> 4;
    p16 ^= v >> 4 & 1;
    v = dtab[w >> 14 & 7u] * m - ntab[w >> 14 & 7u];
    H += v >> 2;
    p16 ^= v >> 2 & 1;
    v = dtab[w >> 16 & 7u] * m - ntab[w >> 16 & 7u];
    H += v;
    p16 ^= v & 1;
    s = (int32_t)((rec & 0x3ffffu) << 14) >> 14;             /* the digits' value: rec's low 18 bits, signed */
    T = (int64_t)(rec - (uint32_t)s) * mul + ((int64_t)(H + (c15 >= 2) - p16) << 16);   /* (rec - s) mul: bits 18 up */
    return (uint32_t)((T + ((int64_t)1 << 19)) >> 20) | 0;     /* below 2^28 */
}

/* ika_fpu__arr for four products at once, on ARM's NEON (the MiSTer's Cortex-A9): the same bits, in 32-bit lanes.
   rec - s is a multiple of 2^18 (s is rec's low 18 bits, signed), so with q = (rec - s) >> 18 (at most 65),
   T = q mul 2^18 + 2^16 (H + c) and the result (T + 2^19) >> 20 = (4 q mul + H + c + 8) >> 4: every term a multiple
   of 2^16 taken out. The result is below 2^28, so that sum is below 2^32 and 32-bit lanes (wrapping) hold it exactly.
   port/tools/fpu_neon_check.c compares it with ika_fpu__arr (qemu-arm). */
#if defined(__ARM_NEON) || defined(__ARM_NEON__)
#include <arm_neon.h>
#define IKA_FPU_NEON 1
static inline uint32x4_t ika_fpu__arr4(uint32x4_t rec, uint32x4_t mul)
{
    const uint32x4_t one = vdupq_n_u32(1);
    uint32x4_t w = vshlq_n_u32(vandq_u32(rec, vdupq_n_u32(0x3ffffu)), 1);
    int32x4_t m = vreinterpretq_s32_u32(mul), H = vdupq_n_s32(0), v;
    uint32x4_t c15 = vdupq_n_u32(0), p16 = vdupq_n_u32(0), t, b0, b1, b2, n;
    int32x4_t d, s, hc;
    uint32x4_t q, r;
#define IKA_ROW(k)                                                                                  \
    t = vshrq_n_u32(w, 2 * (k) > 0 ? 2 * (k) : 1);                                                 \
    if (2 * (k) == 0) t = w;                                                                        \
    b0 = vandq_u32(t, one); b1 = vandq_u32(vshrq_n_u32(t, 1), one); b2 = vandq_u32(vshrq_n_u32(t, 2), one); \
    d = vsubq_s32(vreinterpretq_s32_u32(vaddq_u32(b0, b1)), vreinterpretq_s32_u32(vshlq_n_u32(b2, 1))); \
    n = vbicq_u32(b2, vandq_u32(b0, b1));                                                           \
    v = vsubq_s32(vmulq_s32(d, m), vreinterpretq_s32_u32(n));
    IKA_ROW(0) H = vaddq_s32(H, vshrq_n_s32(v, 16)); c15 = vaddq_u32(c15, vandq_u32(vshrq_n_u32(vreinterpretq_u32_s32(v), 15), one));
    IKA_ROW(1) H = vaddq_s32(H, vshrq_n_s32(v, 14)); c15 = vaddq_u32(c15, vandq_u32(vshrq_n_u32(vreinterpretq_u32_s32(v), 13), one));
    IKA_ROW(2) H = vaddq_s32(H, vshrq_n_s32(v, 12)); c15 = vaddq_u32(c15, vandq_u32(vshrq_n_u32(vreinterpretq_u32_s32(v), 11), one));
    IKA_ROW(3) H = vaddq_s32(H, vshrq_n_s32(v, 10));
    IKA_ROW(4) H = vaddq_s32(H, vshrq_n_s32(v, 8));
    IKA_ROW(5) H = vaddq_s32(H, vshrq_n_s32(v, 6));
    IKA_ROW(6) H = vaddq_s32(H, vshrq_n_s32(v, 4)); p16 = veorq_u32(p16, vandq_u32(vshrq_n_u32(vreinterpretq_u32_s32(v), 4), one));
    IKA_ROW(7) H = vaddq_s32(H, vshrq_n_s32(v, 2)); p16 = veorq_u32(p16, vandq_u32(vshrq_n_u32(vreinterpretq_u32_s32(v), 2), one));
    IKA_ROW(8) H = vaddq_s32(H, v);                 p16 = veorq_u32(p16, vandq_u32(vreinterpretq_u32_s32(v), one));
#undef IKA_ROW
    s = vshrq_n_s32(vreinterpretq_s32_u32(vshlq_n_u32(rec, 14)), 14);          /* rec's low 18 bits, signed */
    q = vshrq_n_u32(vsubq_u32(rec, vreinterpretq_u32_s32(s)), 18);
    /* c = [c15 >= 2] - p16; vcgeq gives all ones (-1) where true */
    hc = vaddq_s32(H, vsubq_s32(vnegq_s32(vreinterpretq_s32_u32(vcgeq_u32(c15, vdupq_n_u32(2)))),
                                vreinterpretq_s32_u32(p16)));
    r = vaddq_u32(vshlq_n_u32(vmulq_u32(q, mul), 2), vreinterpretq_u32_s32(hc));
    return vshrq_n_u32(vaddq_u32(r, vdupq_n_u32(8)), 4);
}
#endif

/* the general case (a NaN or an infinity among the eight operands) */
static inline uint32_t ika_fpu__dot_slow(const uint32_t *mul, int ms, const uint32_t *rec, int rs)
{
    int nan = 0, pinf = 0, ninf = 0, n = 0, i, sign0 = (int)(((mul[0] ^ rec[0]) >> 31) & 1u);
    int psign[4], pexp[4]; int32_t pval[4];
    for (i = 0; i < 4; i++) {
        uint32_t a = mul[i * ms], b = rec[i * rs], fa = a & 0x7fffffu, fb = b & 0x7fffffu;
        int ea = (int)((a >> 23) & 0xffu), eb = (int)((b >> 23) & 0xffu), neg = (int)(((a ^ b) >> 31) & 1u);
        if (ea == 255 || eb == 255) {                                  /* a NaN or an infinity: the model's rules */
            int ia = ea == 255 && fa == 0, ib = eb == 255 && fb == 0, na = ea == 255 && fa != 0, nb = eb == 255 && fb != 0;
            if (na || nb) { nan = 1; continue; }
            if ((ia && eb == 0) || (ib && ea == 0)) { nan = 1; continue; }     /* DN = 1: a denormal is a zero */
            if (neg) ninf++; else pinf++;
            continue;
        }
        if (ea == 0 || eb == 0) continue;
        if (ea + eb <= 75) continue;
        {   int32_t p = (int32_t)ika_fpu__arr(fb | 0x800000u, fa | 0x800000u);
            if (!p) continue;
            psign[n] = neg; pexp[n] = ea + eb; pval[n] = p; n++; }
    }
    if (pinf && ninf) nan = 1;
    if (nan) return 0x7fbfffffu;
    if (pinf + ninf >= 2) return sign0 ? 0xff800000u : 0x7f800000u;
    if (pinf) return 0x7f800000u;
    if (ninf) return 0xff800000u;
    {   int emax = 0, top, sh, e; int64_t S = 0, q; uint32_t sign;
        for (i = 0; i < n; i++) if (pexp[i] > emax) emax = pexp[i];
        for (i = 0; i < n; i++) { int d = emax - pexp[i]; int32_t x = d >= 40 ? 0 : d >= 32 ? 0 : (pval[i] >> d); S += psign[i] ? -(int64_t)x : x; }
        if (!S) return 0u;
        sign = S < 0 ? 1u : 0u; if (S < 0) S = -S;
        top = 63 - __builtin_clzll((unsigned long long)S);
        e = top + emax - 280 + 127;
        sh = top - 23;
        if (sh >= 62) q = 0;
        else if (sh > 0) { int64_t r = S & (((int64_t)1 << sh) - 1), h = (int64_t)1 << (sh - 1); q = S >> sh; q += (r > h) || (r == h && (q & 1)); }
        else q = S * ((int64_t)1 << (-sh));
        if (q >> 24) { q >>= 1; e++; }
        if (e < 1) return sign << 31;
        if (e >= 255) return (sign << 31) | 0x7f800000u;
        return (sign << 31) | ((uint32_t)e << 23) | ((uint32_t)q & 0x7fffffu);
    }
}

/* the four products of an inner product with no NaN and no infinity among its operands (the common case): the same
   sums as ika_fpu__dot_slow, with the products in locals. A zero, a denormal or a product that goes below the normal
   range (ea + eb <= 75) is no product: its exponent is 0, so it is not in the maximum, and its value 0 adds nothing. */
static inline uint32_t ika_fpu__dot_fast(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3,
                                         uint32_t b0, uint32_t b1, uint32_t b2, uint32_t b3)
{
    uint32_t a[4] = { a0, a1, a2, a3 }, b[4] = { b0, b1, b2, b3 };
    uint32_t pv[4] = { 0, 0, 0, 0 };
    int pe[4] = { 0, 0, 0, 0 }, ps[4] = { 0, 0, 0, 0 };
    int i, emax = 0, n = 0, sign0 = (int)((a0 ^ b0) >> 31 & 1u);
    int64_t S = 0;
#ifdef IKA_FPU_NEON
    {   /* the four products at once (ika_fpu__arr4), the ones that are no product then left out as below */
        const uint32x4_t frac = vdupq_n_u32(0x7fffffu), hid = vdupq_n_u32(0x800000u);
        uint32_t all[4];
        vst1q_u32(all, ika_fpu__arr4(vorrq_u32(vandq_u32(vld1q_u32(b), frac), hid), vorrq_u32(vandq_u32(vld1q_u32(a), frac), hid)));
        for (i = 0; i < 4; i++) {
            int ea = (int)(a[i] >> 23 & 0xffu), eb = (int)(b[i] >> 23 & 0xffu);
            if (ea == 0 || eb == 0 || ea + eb <= 75 || !all[i]) continue;
            pv[i] = all[i]; pe[i] = ea + eb; ps[i] = (int)((a[i] ^ b[i]) >> 31 & 1u); n++;
            if (pe[i] > emax) emax = pe[i];
        }
    }
#else
    for (i = 0; i < 4; i++) {
        int ea = (int)(a[i] >> 23 & 0xffu), eb = (int)(b[i] >> 23 & 0xffu);
        if (ea == 0 || eb == 0 || ea + eb <= 75) continue;
        {   uint32_t p = ika_fpu__arr((b[i] & 0x7fffffu) | 0x800000u, (a[i] & 0x7fffffu) | 0x800000u);
            if (!p) continue;
            pv[i] = p; pe[i] = ea + eb; ps[i] = (int)((a[i] ^ b[i]) >> 31 & 1u); n++;
            if (pe[i] > emax) emax = pe[i];
        }
    }
#endif
    (void)sign0;
    if (!n) return 0u;
    for (i = 0; i < 4; i++) {
        int d = emax - pe[i];
        int32_t x = d >= 32 ? 0 : (int32_t)(pv[i] >> d);
        S += ps[i] ? -(int64_t)x : x;
    }
    if (!S) return 0u;
    {   int top, sh, e; int64_t q; uint32_t sign;
        sign = S < 0 ? 1u : 0u; if (S < 0) S = -S;
        top = 63 - __builtin_clzll((unsigned long long)S);
        e = top + emax - 280 + 127;
        sh = top - 23;
        if (sh >= 62) q = 0;
        else if (sh > 0) { int64_t r = S & (((int64_t)1 << sh) - 1), h = (int64_t)1 << (sh - 1); q = S >> sh; q += (r > h) || (r == h && (q & 1)); }
        else q = S * ((int64_t)1 << (-sh));
        if (q >> 24) { q >>= 1; e++; }
        if (e < 1) return sign << 31;
        if (e >= 255) return (sign << 31) | 0x7f800000u;
        return (sign << 31) | ((uint32_t)e << 23) | ((uint32_t)q & 0x7fffffu);
    }
}

/* one inner product: mul[0], mul[ms], .. and rec[0], rec[rs], .. (FIPR: FVm and FVn; FTRV: the vector and a matrix row) */
static inline uint32_t ika_fpu__dot(const uint32_t *mul, int ms, const uint32_t *rec, int rs)
{
    uint32_t a0 = mul[0], a1 = mul[ms], a2 = mul[2 * ms], a3 = mul[3 * ms];
    uint32_t b0 = rec[0], b1 = rec[rs], b2 = rec[2 * rs], b3 = rec[3 * rs];
    if (((a0 >> 23 & 0xffu) == 255) | ((a1 >> 23 & 0xffu) == 255) | ((a2 >> 23 & 0xffu) == 255) | ((a3 >> 23 & 0xffu) == 255) |
        ((b0 >> 23 & 0xffu) == 255) | ((b1 >> 23 & 0xffu) == 255) | ((b2 >> 23 & 0xffu) == 255) | ((b3 >> 23 & 0xffu) == 255))
        return ika_fpu__dot_slow(mul, ms, rec, rs);
    return ika_fpu__dot_fast(a0, a1, a2, a3, b0, b1, b2, b3);
}

#ifdef IKA_FPU_NEON
/* ika_fpu__dot in NEON from start to end for operands with no NaN and no infinity: the products (ika_fpu__arr4), the
   ones that are no product made 0 with exponent 0 (as ika_fpu__dot_fast leaves them out), each shifted to the largest
   exponent, signed, and summed in 32 bits (four values below 2^28); only the sum and the exponent come back to the
   ARM's registers (each move between the two is slow on the A9), then rounded as ika_fpu__dot_fast rounds. */
static inline uint32_t ika_fpu__round(int32_t S, int emax)
{
    int top, sh, e; uint32_t q, sign;
    if (!S) return 0u;
    sign = S < 0 ? 1u : 0u;
    {   uint32_t u = S < 0 ? (uint32_t)-S : (uint32_t)S;
        top = 31 - __builtin_clz(u);
        e = top + emax - 280 + 127;
        sh = top - 23;
        if (sh > 0) { uint32_t r = u & ((1u << sh) - 1), h = 1u << (sh - 1); q = u >> sh; q += (r > h) || (r == h && (q & 1)); }
        else q = u << (-sh);
    }
    if (q >> 24) { q >>= 1; e++; }
    if (e < 1) return sign << 31;
    if (e >= 255) return (sign << 31) | 0x7f800000u;
    return (sign << 31) | ((uint32_t)e << 23) | (q & 0x7fffffu);
}
/* a and b: the operands' bits; 1 when there is a NaN or an infinity (the caller takes the general path) */
static inline int ika_fpu__dotv(uint32x4_t a, uint32x4_t b, uint32_t *out)
{
    const uint32x4_t frac = vdupq_n_u32(0x7fffffu), hid = vdupq_n_u32(0x800000u), ff = vdupq_n_u32(0xffu);
    uint32x4_t ea = vandq_u32(vshrq_n_u32(a, 23), ff), eb = vandq_u32(vshrq_n_u32(b, 23), ff), pe, ok, p, x, neg;
    uint32x2_t m2;
    int32x2_t s2;
    int emax;
    /* any exponent 255 */
    m2 = vpmax_u32(vget_low_u32(vmaxq_u32(ea, eb)), vget_high_u32(vmaxq_u32(ea, eb)));
    m2 = vpmax_u32(m2, m2);
    if (vget_lane_u32(m2, 0) == 255u) return 1;
    p = ika_fpu__arr4(vorrq_u32(vandq_u32(b, frac), hid), vorrq_u32(vandq_u32(a, frac), hid));
    pe = vaddq_u32(ea, eb);
    ok = vandq_u32(vandq_u32(vtstq_u32(ea, ea), vtstq_u32(eb, eb)), vandq_u32(vcgtq_u32(pe, vdupq_n_u32(75)), vtstq_u32(p, p)));
    p = vandq_u32(p, ok);
    pe = vandq_u32(pe, ok);
    m2 = vpmax_u32(vget_low_u32(pe), vget_high_u32(pe));
    m2 = vpmax_u32(m2, m2);
    emax = (int)vget_lane_u32(m2, 0);
    {   /* p >> (emax - pe), 0 from a shift of 32 or more (the shift kept to 32: NEON takes the count's low byte) */
        uint32x4_t d = vminq_u32(vsubq_u32(vdupq_n_u32((uint32_t)emax), pe), vdupq_n_u32(32));
        x = vshlq_u32(p, vnegq_s32(vreinterpretq_s32_u32(d)));
    }
    neg = vreinterpretq_u32_s32(vshrq_n_s32(vreinterpretq_s32_u32(veorq_u32(a, b)), 31));     /* all ones if negative */
    x = vsubq_u32(veorq_u32(x, neg), neg);
    s2 = vpadd_s32(vreinterpret_s32_u32(vget_low_u32(x)), vreinterpret_s32_u32(vget_high_u32(x)));
    s2 = vpadd_s32(s2, s2);
    *out = ika_fpu__round(vget_lane_s32(s2, 0), emax);
    return 0;
}
#endif

/* FIPR fvm, fvn: a . b, one rounding, to nearest, DN = 1 */
static inline float ika_fipr(const float a[4], const float b[4])
{
    uint32_t x[4], y[4], r;
    float f;
    if (ika_fpu_plain) return (float)((double)a[0] * b[0] + (double)a[1] * b[1] + (double)a[2] * b[2] + (double)a[3] * b[3]);
    memcpy(x, a, 16), memcpy(y, b, 16);
#ifdef IKA_FPU_NEON
    if (ika_fpu__dotv(vld1q_u32(x), vld1q_u32(y), &r))
#endif
    r = ika_fpu__dot(x, 1, y, 1);
    memcpy(&f, &r, 4);
    return f;
}

/* FTRV xmtrx, fv: out = XMTRX times v (XMTRX as the XF registers hold it: row k is xm[k], xm[4+k], xm[8+k], xm[12+k]);
   out may be v */
static inline void ika_ftrv(const float xm[16], const float v[4], float out[4])
{
    uint32_t m[16], f[4], r[4];
    int i;
    if (ika_fpu_plain) {
        float o[4];
        for (i = 0; i < 4; i++)
            o[i] = (float)((double)v[0] * xm[i] + (double)v[1] * xm[4 + i] + (double)v[2] * xm[8 + i] + (double)v[3] * xm[12 + i]);
        memcpy(out, o, 16);
        return;
    }
    memcpy(m, xm, sizeof m);
    memcpy(f, v, sizeof f);
#ifdef IKA_FPU_NEON
    {   /* the rows at once: vld4q de-interleaves, so lane set k is m[k], m[4+k], m[8+k], m[12+k] (row k) */
        uint32x4x4_t rows = vld4q_u32(m);
        uint32x4_t fv = vld1q_u32(f);
        if (ika_fpu__dotv(fv, rows.val[0], &r[0])) r[0] = ika_fpu__dot(f, 1, m + 0, 4);
        if (ika_fpu__dotv(fv, rows.val[1], &r[1])) r[1] = ika_fpu__dot(f, 1, m + 1, 4);
        if (ika_fpu__dotv(fv, rows.val[2], &r[2])) r[2] = ika_fpu__dot(f, 1, m + 2, 4);
        if (ika_fpu__dotv(fv, rows.val[3], &r[3])) r[3] = ika_fpu__dot(f, 1, m + 3, 4);
    }
#else
    for (i = 0; i < 4; i++) r[i] = ika_fpu__dot(f, 1, m + i, 4);
#endif
    for (i = 0; i < 4; i++) memcpy(&out[i], &r[i], 4);
}

/* FSCA FPUL, DRn: sin and cos of the low 16 bits of the angle (a turn is 65536) */
extern const float *ika_fsca_tab __attribute__((weak));    /* host/lib.c: the model's answers for every angle */
static inline void ika_fsca(unsigned ang, float *s, float *c)
{
    if (&ika_fsca_tab != 0 && ika_fsca_tab) {           /* the same bits, looked up: FPUL's low 16 bits are all it takes */
        const float *e = ika_fsca_tab + 2 * (ang & 0xFFFFu);
        *s = e[0], *c = e[1];
        return;
    }
    sh4_fsca_f(ang & 0xFFFFu, 0, s, c);
}

/* FSRRA: 1 / sqrt(x) */
static inline float ika_fsrra(float x)
{
    if (ika_fpu_plain) return 1.0f / sqrtf(x);
    return sh4_fsrra_f(x, 0);
}

#endif
