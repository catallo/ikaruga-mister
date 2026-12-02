/* fpu_neon_check.c: ika_fpu__arr4 (NEON, four products at once) against ika_fpu__arr (scalar), bit for bit: every
   24-bit mantissa (hidden bit set) against the edge multipliers, then random pairs. Built for armhf, run in qemu-arm:
     arm-linux-gnueabihf-gcc -O2 -mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard -static -Iinclude tools/fpu_neon_check.c */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "sh4_fpu_host.h"

static uint64_t rng = 0x9E3779B97F4A7C15ull;
static uint32_t rnd(void) { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return (uint32_t)rng; }

int ika_fpu_plain;
static long bad;
static void check4(const uint32_t rec[4], const uint32_t mul[4])
{
    uint32_t out[4];
    int i;
    vst1q_u32(out, ika_fpu__arr4(vld1q_u32(rec), vld1q_u32(mul)));
    for (i = 0; i < 4; i++) {
        uint32_t want = ika_fpu__arr(rec[i], mul[i]);
        if (out[i] != want && bad++ < 20)
            printf("differ: rec %06X mul %06X: neon %08X scalar %08X\n", rec[i], mul[i], out[i], want);
    }
}

int main(void)
{
    static const uint32_t edge[] = { 0x800000u, 0x800001u, 0xFFFFFFu, 0xFFFFFEu, 0xC00000u, 0xAAAAAAu, 0xD55555u, 0x8FFFFFu };
    uint32_t rec[4], mul[4], r, e;
    long n = 0, i;
    for (e = 0; e < sizeof edge / sizeof edge[0]; e++)
        for (r = 0x800000u; r <= 0xFFFFFFu; r += 4) {
            int k;
            for (k = 0; k < 4; k++) rec[k] = r + k, mul[k] = edge[e];
            check4(rec, mul); n += 4;
            for (k = 0; k < 4; k++) rec[k] = edge[e], mul[k] = r + k;
            check4(rec, mul); n += 4;
        }
    for (i = 0; i < 16000000; i++) {
        int k;
        for (k = 0; k < 4; k++) rec[k] = 0x800000u | (rnd() & 0x7FFFFFu), mul[k] = 0x800000u | (rnd() & 0x7FFFFFu);
        check4(rec, mul); n += 4;
    }
    {   /* whole inner products: the fast path (NEON products) against the general path (scalar), every kind of operand */
        long dots = 0, dbad = 0;
        for (i = 0; i < 20000000; i++) {
            uint32_t x[4], y[4];
            int k;
            for (k = 0; k < 4; k++) {
                uint32_t u = rnd(), kind = u & 15, e;
                e = kind == 0 ? 0 : kind == 1 ? (rnd() & 3) : kind < 4 ? (rnd() & 0xFE) : 100 + (rnd() & 55);  /* zero, tiny, any, typical */
                x[k] = (rnd() & 0x807FFFFFu) | (e << 23);
                u = rnd(); kind = u & 15;
                e = kind == 0 ? 0 : kind == 1 ? (rnd() & 3) : kind < 4 ? (rnd() & 0xFE) : 100 + (rnd() & 55);
                y[k] = (rnd() & 0x807FFFFFu) | (e << 23);
                if ((u >> 8 & 7) == 0 && k) { x[k] = x[0]; y[k] = y[0] ^ 0x80000000u; }   /* cancellation */
            }
            {   uint32_t f = ika_fpu__dot(x, 1, y, 1), g = ika_fpu__dot_slow(x, 1, y, 1), h;
                float fa[4], fb[4], fr, m16[16], out[4];
                dots++;
                if (f != g && dbad++ < 20) printf("dot differs: %08X\n", f ^ g);
                if (!ika_fpu__dotv(vld1q_u32(x), vld1q_u32(y), &h) && h != g && dbad++ < 20)
                    printf("dotv differs: %08X %08X . %08X %08X: %08X want %08X\n", x[0], x[1], y[0], y[1], h, g);
                memcpy(fa, x, 16), memcpy(fb, y, 16);
                fr = ika_fipr(fa, fb);
                memcpy(&h, &fr, 4);
                if (h != g && dbad++ < 20) printf("fipr differs\n");
                if ((i & 7) == 0) {     /* ftrv: the vector against a matrix of these operands, each row checked */
                    uint32_t mm[16], want, got;
                    int rr, cc;
                    for (rr = 0; rr < 16; rr++) mm[rr] = (rr & 1) ? y[rr & 3] ^ (rnd() & 0x00700000u) : x[(rr + 1) & 3];
                    memcpy(m16, mm, 64);
                    ika_ftrv(m16, fb, out);
                    for (rr = 0; rr < 4; rr++) {
                        uint32_t row[4];
                        for (cc = 0; cc < 4; cc++) row[cc] = mm[cc * 4 + rr];
                        want = ika_fpu__dot_slow(y, 1, row, 1);
                        memcpy(&got, &out[rr], 4);
                        if (got != want && dbad++ < 20) printf("ftrv row %d differs: %08X want %08X\n", rr, got, want);
                    }
                }
            }
        }
        printf("%ld inner products, %ld differ\n", dots, dbad);
        bad += dbad;
    }
    printf("%ld products, %ld differ\n", n, bad);
    return bad != 0;
}
