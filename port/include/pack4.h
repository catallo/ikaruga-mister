/* pack4.h: four colour floats (0 to 1) as an ARGB word, as the TA's decoder (host/ta.c) and the port's own library
   (own/) make a vertex's colours */
#ifndef IKA_PACK4_H
#define IKA_PACK4_H
#include <stdint.h>

/* four colour floats (0 to 1) as ARGB bytes: each times 255 plus a half, cut to 0..255 */
#if defined(__ARM_NEON) || defined(__ARM_NEON__)
#include <arm_neon.h>
/* the four at once (a heavy frame packs ~30,000: one at a time they were 6% of the game's thread on the MiSTer): the
   same product and sum, the conversion cutting below 0 and a NaN to 0 as the comparisons did, 255 the most; the
   bytes b, g, r, a in memory order are the ARGB word */
static inline uint32_t pack4(float a, float r, float gg, float b)
{
    float in[4] = { b, gg, r, a };
    uint32x4_t q = vcvtq_u32_f32(vaddq_f32(vmulq_n_f32(vld1q_f32(in), 255.0f), vdupq_n_f32(0.5f)));
    uint16x4_t h = vqmovn_u32(q);
    uint8x8_t o = vqmovn_u16(vcombine_u16(h, h));
    return vget_lane_u32(vreinterpret_u32_u8(o), 0);
}
#else
static inline uint32_t pack4(float a, float r, float gg, float b)
{
    int q[4], i;
    float v[4] = { a, r, gg, b };
    for (i = 0; i < 4; i++) {
        float t = v[i] * 255.0f + 0.5f;
        q[i] = t < 0 ? 0 : t > 255 ? 255 : (int)t;
    }
    return (uint32_t)q[0] << 24 | (uint32_t)q[1] << 16 | (uint32_t)q[2] << 8 | (uint32_t)q[3];
}
#endif

#endif
