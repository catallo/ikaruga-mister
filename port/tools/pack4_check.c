/* pack4_check.c: ta.c's NEON pack4 against its scalar form, bit for bit (qemu-arm):
     arm-linux-gnueabihf-gcc -O2 -mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard -static tools/pack4_check.c */
#include <arm_neon.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static inline uint32_t pack4n(float a, float r, float gg, float b)
{
    float in[4] = { b, gg, r, a };
    uint32x4_t q = vcvtq_u32_f32(vaddq_f32(vmulq_n_f32(vld1q_f32(in), 255.0f), vdupq_n_f32(0.5f)));
    uint16x4_t h = vqmovn_u32(q);
    uint8x8_t o = vqmovn_u16(vcombine_u16(h, h));
    return vget_lane_u32(vreinterpret_u32_u8(o), 0);
}
static uint32_t pack4s(float a, float r, float gg, float b)
{
    int q[4], i;
    volatile float v[4] = { a, r, gg, b };
    for (i = 0; i < 4; i++) {
        volatile float t = v[i] * 255.0f + 0.5f;
        q[i] = t < 0 ? 0 : t > 255 ? 255 : (int)t;
    }
    return (uint32_t)q[0] << 24 | (uint32_t)q[1] << 16 | (uint32_t)q[2] << 8 | (uint32_t)q[3];
}
static uint64_t rng = 0x9E3779B97F4A7C15ull;
static uint32_t rnd(void) { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return (uint32_t)rng; }
static float fl(uint32_t u) { float x; memcpy(&x, &u, 4); return x; }
int main(void)
{
    long n = 0, bad = 0, i;
    /* the game's FPSCR: flush to zero, as the port sets it (ika_fpu_init) */
    { unsigned fpscr; __asm__ volatile("vmrs %0, fpscr" : "=r"(fpscr)); fpscr |= 1u << 24; __asm__ volatile("vmsr fpscr, %0" : : "r"(fpscr)); }
    for (i = 0; i < 40000000; i++) {
        float c[4];
        int k;
        for (k = 0; k < 4; k++) {
            uint32_t kind = rnd() & 15;
            c[k] = kind < 9 ? (float)(rnd() & 0xFFFFFF) / 16777215.0f              /* 0..1 */
                 : kind < 11 ? (float)(int)(rnd() % 513 - 128) / 256.0f             /* -0.5..1.5, the byte edges */
                 : kind == 11 ? ((float)(rnd() & 255) + 0.5f) / 255.0f              /* at a rounding edge */
                 : kind == 12 ? fl(rnd())                                           /* any bits: huge, tiny, NaN, infinity */
                 : kind == 13 ? fl(rnd() & 0x807FFFFFu)                             /* denormals */
                 : (float)(rnd() & 255) / 255.0f;
        }
        {
            uint32_t a = pack4n(c[0], c[1], c[2], c[3]), b = pack4s(c[0], c[1], c[2], c[3]);
            n++;
            if (a != b && bad++ < 10) {
                uint32_t u[4]; memcpy(u, c, 16);
                printf("differ: %08X %08X %08X %08X: neon %08X scalar %08X\n", u[0], u[1], u[2], u[3], a, b);
            }
        }
    }
    printf("%ld colours, %ld differ\n", n, bad);
    return bad != 0;
}
