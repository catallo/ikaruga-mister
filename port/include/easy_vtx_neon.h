/* easy_vtx_neon.h: the Easy models' vertex through the matrix, in NEON from start to end (match/src/nj_cnk_vertex.c's
   cnk_easy_vertices_fast, on the MiSTer's Cortex-A9; port/tools/easy_vtx_check.c tries it in qemu-arm).
   The matrix's columns come scaled (x by the screen's xad, y by yad, z by -1), so the product's lanes are the screen's
   x and y before the divide, the view depth zn, and w. The divide is NEON's reciprocal estimate with two Newton steps
   (a bit or two off the true quotient in the last place): the A9's VFP divide, and each move between VFP and NEON
   registers around it, cost more than the rest of the vertex. Only for what is drawn. */
#ifndef EASY_VTX_NEON_H
#define EASY_VTX_NEON_H
#include <arm_neon.h>
#include <stdint.h>

typedef struct {
    float32x4_t c0, c1, c2, c3;     /* the columns, scaled */
    float32x4_t ctr;                /* cx, cy, 0, 0 */
    uint32x4_t near;                /* minus the count of vertices whose zn is not above 1, in each lane */
    float32x4_t tx, ty, tz, cx, cy; /* four at once: column 3's x, y, zn and the centre's x and y, in every lane */
    uint32x4_t near4;               /* minus the count, a lane each of the four */
} EASY_XF;

static inline void easy_xf_set(EASY_XF *t, const float *m, float xad, float yad, float cx, float cy)
{
    float sc[4], ctr[4];
    float32x4_t scale;
    sc[0] = xad, sc[1] = yad, sc[2] = -1.0f, sc[3] = 1.0f;
    ctr[0] = cx, ctr[1] = cy, ctr[2] = 0.0f, ctr[3] = 0.0f;
    scale = vld1q_f32(sc);
    t->c0 = vmulq_f32(vld1q_f32(m), scale);
    t->c1 = vmulq_f32(vld1q_f32(m + 4), scale);
    t->c2 = vmulq_f32(vld1q_f32(m + 8), scale);
    t->c3 = vmulq_f32(vld1q_f32(m + 12), scale);
    t->ctr = vld1q_f32(ctr);
    t->near = vdupq_n_u32(0);
    t->tx = vdupq_lane_f32(vget_low_f32(t->c3), 0);
    t->ty = vdupq_lane_f32(vget_low_f32(t->c3), 1);
    t->tz = vdupq_lane_f32(vget_high_f32(t->c3), 0);
    t->cx = vdupq_n_f32(cx);
    t->cy = vdupq_n_f32(cy);
    t->near4 = vdupq_n_u32(0);
}

/* src: x, y, z (a fourth float is read and not used). The answer's lanes: screen x, screen y, 1/zn, and one not to be
   used (the caller writes the fourth word) */
static inline float32x4_t easy_xf_vertex(EASY_XF *t, const float *src)
{
    static const uint32_t lane2[4] = { 0, 0, 0xFFFFFFFFu, 0 };
    float32x4_t s = vld1q_f32(src);
    float32x2_t lo = vget_low_f32(s), hi = vget_high_f32(s);
    float32x4_t r = vmlaq_lane_f32(vmlaq_lane_f32(vmlaq_lane_f32(t->c3, t->c0, lo, 0), t->c1, lo, 1), t->c2, hi, 0);
    float32x4_t zn = vdupq_lane_f32(vget_high_f32(r), 0);
    float32x4_t e = vrecpeq_f32(zn);
    e = vmulq_f32(vrecpsq_f32(zn, e), e);
    e = vmulq_f32(vrecpsq_f32(zn, e), e);
    t->near = vaddq_u32(t->near, vmvnq_u32(vcgtq_f32(zn, vdupq_n_f32(1.0f))));
    r = vmlaq_f32(t->ctr, r, e);
    return vbslq_f32(vld1q_u32(lane2), e, r);
}

/* four vertices at once, their x, y and z each in a vector (vld3q, vld4q take them apart): the same sums in the same
   order as easy_xf_vertex, a lane a vertex (the A9's NEON works one instruction after another: four vertices for the
   instructions of one). The answer: the four's screen x, screen y, 1/zn, and w4 as it came (vst4q puts them together) */
static inline float32x4x4_t easy_xf_four(EASY_XF *t, float32x4_t x, float32x4_t y, float32x4_t z, float32x4_t w4)
{
    float32x2_t a0 = vget_low_f32(t->c0), a1 = vget_low_f32(t->c1), a2 = vget_low_f32(t->c2);
    float32x2_t b0 = vget_high_f32(t->c0), b1 = vget_high_f32(t->c1), b2 = vget_high_f32(t->c2);
    float32x4_t px = vmlaq_lane_f32(vmlaq_lane_f32(vmlaq_lane_f32(t->tx, x, a0, 0), y, a1, 0), z, a2, 0);
    float32x4_t py = vmlaq_lane_f32(vmlaq_lane_f32(vmlaq_lane_f32(t->ty, x, a0, 1), y, a1, 1), z, a2, 1);
    float32x4_t zn = vmlaq_lane_f32(vmlaq_lane_f32(vmlaq_lane_f32(t->tz, x, b0, 0), y, b1, 0), z, b2, 0);
    float32x4_t e = vrecpeq_f32(zn);
    float32x4x4_t o;
    e = vmulq_f32(vrecpsq_f32(zn, e), e);
    e = vmulq_f32(vrecpsq_f32(zn, e), e);
    t->near4 = vaddq_u32(t->near4, vmvnq_u32(vcgtq_f32(zn, vdupq_n_f32(1.0f))));
    o.val[0] = vmlaq_f32(t->cx, px, e);
    o.val[1] = vmlaq_f32(t->cy, py, e);
    o.val[2] = e;
    o.val[3] = w4;
    return o;
}

static inline int easy_xf_near(const EASY_XF *t)
{
    uint32x2_t s = vadd_u32(vget_low_u32(t->near4), vget_high_u32(t->near4));
    return -(int)(vgetq_lane_u32(t->near, 0) + vget_lane_u32(s, 0) + vget_lane_u32(s, 1));
}

/* the Easy light's intensity: the light (d[0..2]) dotted with the normal, plus the ambient d[3], at least the ambient;
   n: the normal's three floats (a fourth is read and not used). The answer in both lanes */
static inline float32x2_t easy_xf_light(float32x4_t d, const float *n)
{
    float32x4_t p = vmulq_f32(vsetq_lane_f32(0.0f, d, 3), vld1q_f32(n));
    float32x2_t a = vadd_f32(vget_low_f32(p), vget_high_f32(p));
    float32x2_t amb = vdup_lane_f32(vget_high_f32(d), 1);
    a = vadd_f32(vpadd_f32(a, a), amb);
    return vmax_f32(a, amb);
}
#endif
