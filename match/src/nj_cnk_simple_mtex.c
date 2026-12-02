/* nj_cnk_simple_mtex.c: the Simple multi-light chunk model's textured strips: njCnkSimpleMultiTexture, the Diff form (njCnkSimpleMultiTextureDiff: the diffuse factors of the
   set, m0 to m3 and o0 to o2), the environment form (njCnkSimpleMultiTextureEnv, with the rotated normal for the texture
   coordinates) and the Diff environment form (njCnkSimpleMultiTextureDiffEnv). Each vertex of the screen-vertex buffer is 16
   words (64 bytes): 0 zn, 1 and 2 the screen x and y, 3 1 / zn, 4 to 7 the light terms, 8 to 11 the rest (10 and 11 the
   normal, for the environment forms), 12 to 15 the rest. A vertex goes to the store queue as two 32-byte blocks: the header
   (0xE0000000, or 0xF0000000 for a strip's last), x, y, 1 / zn and the texture u and v; then the colour block. Words 6 and 7
   of the header block are left alone. A strip's triples are an index, u and v (the environment forms skip u and v); the
   triangles are written as njCnkSimplePolygon does (the facing test on the screen positions, the sign from nj_flags bit 31
   and the strip count's sign), and the frame's drawn and calculated polygon counts grow. The blocks are sent as the game's
   pref does. The Clip forms (njCnkSimpleMultiTextureClip and the others, at the end) walk the strips as the plain forms do, with a
   vertex not in front ending the strip, and cut a triangle with the game's textured NearClip routines. */
#include "sdk.h"
#include "nj_cnk_simple.h"
#include "nj_cnk_simple_te.h"
#include "nj_cnk_simple_mnclip.h"

/* the vertex E at store-queue address A: the header block (the header H, the entry's x and y, its 1 / zn, u and v U and V),
   then the colour block (the entry's word 4 times m0, words 5 to 7 plus o0 to o2, words 12 to 15 as they are). Words 6 and 7
   of the header block are left as they were. */
#define MTX_VERTEX(A, E, H, U, V, M0, O0, O1, O2) { \
    volatile Uint32 *x_ = SQ_PTR(A); \
    x_[0] = (H); x_[1] = cnk_bits((E)[1]); x_[2] = cnk_bits((E)[2]); x_[3] = cnk_bits((E)[3]); \
    x_[4] = cnk_bits(U); x_[5] = cnk_bits(V); \
    SQ_SEND(x_); \
    x_ = SQ_PTR((A) + 32); \
    x_[0] = cnk_bits((E)[4] * (M0)); x_[1] = cnk_bits((E)[5] + (O0)); x_[2] = cnk_bits((E)[6] + (O1)); \
    x_[3] = cnk_bits((E)[7] + (O2)); \
    x_[4] = ((Uint32 *)(E))[12]; x_[5] = ((Uint32 *)(E))[13]; x_[6] = ((Uint32 *)(E))[14]; x_[7] = ((Uint32 *)(E))[15]; \
    SQ_SEND(x_); \
}

/* the same vertex with the colour block's four words C0 to C3 given: the two blocks at A and A + 32. The game's routines
   do not write the colour block's word 4 (the entry's word 12): it keeps what the queue had there, so it is not written. */
#define MTX_BLOCKS(A, E, H, U, V, C0, C1, C2, C3) { \
    volatile Uint32 *x_ = SQ_PTR(A); \
    x_[0] = (H); x_[1] = cnk_bits((E)[1]); x_[2] = cnk_bits((E)[2]); x_[3] = cnk_bits((E)[3]); \
    x_[4] = cnk_bits(U); x_[5] = cnk_bits(V); \
    SQ_SEND(x_); \
    x_ = SQ_PTR((A) + 32); \
    x_[0] = cnk_bits(C0); x_[1] = cnk_bits(C1); x_[2] = cnk_bits(C2); x_[3] = cnk_bits(C3); \
    x_[5] = ((Uint32 *)(E))[13]; x_[6] = ((Uint32 *)(E))[14]; x_[7] = ((Uint32 *)(E))[15]; \
    SQ_SEND(x_); \
}

/* the no-scroll environment form's vertex: MTX_BLOCKS with the colour block's word 4 the entry's word 12 (the game writes it there;
   the scroll form leaves that word as the queue has it) */
#define MTX_BLOCKS_W4(A, E, H, U, V, C0, C1, C2, C3) { \
    volatile Uint32 *x_ = SQ_PTR(A); \
    x_[0] = (H); x_[1] = cnk_bits((E)[1]); x_[2] = cnk_bits((E)[2]); x_[3] = cnk_bits((E)[3]); \
    x_[4] = cnk_bits(U); x_[5] = cnk_bits(V); \
    SQ_SEND(x_); \
    x_ = SQ_PTR((A) + 32); \
    x_[0] = cnk_bits(C0); x_[1] = cnk_bits(C1); x_[2] = cnk_bits(C2); x_[3] = cnk_bits(C3); \
    x_[4] = ((Uint32 *)(E))[12]; x_[5] = ((Uint32 *)(E))[13]; x_[6] = ((Uint32 *)(E))[14]; x_[7] = ((Uint32 *)(E))[15]; \
    SQ_SEND(x_); \
}
#define MTE0_VERTEX(A, E, H, SU, SV) MTX_BLOCKS_W4(A, E, H, CNK_FMAC(0.5f, (E)[10], SU), CNK_FMAC(0.5f, (E)[11], SV), \
    (E)[4] * m0, (E)[5] + o0, (E)[6] + o1, (E)[7] + o2)

/* a vertex is 64 bytes: the blocks at A and A + 32 */
#define MTX_STRIDE 64

/* the Diff vertex: the strip's u and v, the colour factors m0 to m3 and offsets o0 to o2 of the set */
#define MTD_VERTEX(A, E, H, U, V) MTX_BLOCKS(A, E, H, U, V, (E)[4] * m0, CNK_FMAC((E)[5], m1, o0), \
    CNK_FMAC((E)[6], m2, o1), CNK_FMAC((E)[7], m3, o2))

/* the environment vertices: the texture coordinates are the scroll (su, sv) plus half the entry's words 10 and 11 */
#define MTE_VERTEX(A, E, H, SU, SV) MTX_BLOCKS(A, E, H, CNK_FMAC(0.5f, (E)[10], SU), CNK_FMAC(0.5f, (E)[11], SV), \
    (E)[4] * m0, (E)[5] + o0, (E)[6] + o1, (E)[7] + o2)

/* the Diff environment vertex */
#define MTDE_VERTEX(A, E, H, SU, SV) MTX_BLOCKS(A, E, H, CNK_FMAC(0.5f, (E)[10], SU), CNK_FMAC(0.5f, (E)[11], SV), \
    (E)[4] * m0, CNK_FMAC((E)[5], m1, o0), CNK_FMAC((E)[6], m2, o1), CNK_FMAC((E)[7], m3, o2))

/* the game's environment form without the uv scroll (8C047D18: _njCnkSimpleMultiTextureEnv), which njCnkSimpleMultiTextureEnv
   calls when nj_flags bit 17 is clear (defined at the end of this file) */
Uint32 *njCnkSimpleMultiTextureEnvNoScroll(Float m0, Float o0, Float o1, Float o2, Sint16 *p, Float *vbuf, Sint32 flags,
                                           Uint32 *out);

/* 8C0458BC: njCnkSimpleMultiTexture(scale, m0, o0, o1, o2, strips, vbuf, flags, out): the facing triangles of a textured
   strip chunk, the colour factors as the listing has them; returns the next block */
Uint32 *njCnkSimpleMultiTexture(Float scale, Float m0, Float o0, Float o1, Float o2, Sint16 *p, Float *vbuf, Sint32 flags,
                                Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 draw = 0, calc = 0;
    Sint32 n, run;
    Float *v0, *v1, *v2;
    Float u0, w0, u1, w1, u2, w2;
    Float sign, cross;
    Uint32 fl = nj_flags;

    do {
        n = *p++;
        v0 = vbuf + (*p++) * 16;
        sign = 1.0f;
        if (fl & 0x80000000)
            sign = -1.0f;
        if (n < 0) {
            n = -n;
            sign = -sign;
        }
        calc += n;
        n -= 2;
        run = 0;
        u0 = (Float)(*p++) * scale;
        w0 = (Float)(*p++) * scale;
        v1 = vbuf + (*p++) * 16;
        u1 = (Float)(*p++) * scale;
        w1 = (Float)(*p++) * scale;
        do {
            v2 = vbuf + (*p++) * 16;
            u2 = (Float)(*p++) * scale;
            w2 = (Float)(*p++) * scale;
            cross = ((v2[2] - v1[2]) * (v0[1] - v1[1]) - (v2[1] - v1[1]) * (v0[2] - v1[2])) * sign;
            sign = -sign;
            if (0.0f < cross) {
                if (run == 0) {
                    MTX_VERTEX(o, v0, 0xE0000000, u0, w0, m0, o0, o1, o2);
                    o += MTX_STRIDE;
                    run++;
                }
                MTX_VERTEX(o, v1, 0xE0000000, u1, w1, m0, o0, o1, o2);
                o += MTX_STRIDE;
                run++;
            } else if (run != 0) {
                MTX_VERTEX(o, v1, 0xF0000000, u1, w1, m0, o0, o1, o2);
                o += MTX_STRIDE;
                run++;
                draw += run;
                run = 0;
            }
            p += skip;
            v0 = v1;
            v1 = v2;
            n--;
            u0 = u1; w0 = w1;
            u1 = u2; w1 = w2;
        } while (n != 0);
        if (run != 0) {
            MTX_VERTEX(o, v2, 0xF0000000, u2, w2, m0, o0, o1, o2);
            o += MTX_STRIDE;
            draw += run + 1;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}

/* 8C045F4C: njCnkSimpleMultiTextureDiff(scale, m0, m1, m2, m3, o0, o1, o2, strips, vbuf, flags, out): the facing textured
   strips of the set's diffuse form: as the routine above, with the colour words 5 to 7 the entry's word times m1, m2 and m3
   plus o0, o1 and o2 (the game's fmac, which CNK_FMAC makes); returns the next block */
Uint32 *njCnkSimpleMultiTextureDiff(Float scale, Float m0, Float m1, Float m2, Float m3, Float o0, Float o1, Float o2,
                                    Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 draw = 0, calc = 0;
    Sint32 n, run;
    Float *v0, *v1, *v2;
    Float u0, w0, u1, w1, u2, w2;
    Float sign, cross;
    Uint32 fl = nj_flags;

    do {
        n = *p++;
        v0 = vbuf + (*p++) * 16;
        sign = 1.0f;
        if (fl & 0x80000000)
            sign = -1.0f;
        if (n < 0) {
            n = -n;
            sign = -sign;
        }
        calc += n;
        n -= 2;
        run = 0;
        u0 = (Float)(*p++) * scale;
        w0 = (Float)(*p++) * scale;
        v1 = vbuf + (*p++) * 16;
        u1 = (Float)(*p++) * scale;
        w1 = (Float)(*p++) * scale;
        do {
            v2 = vbuf + (*p++) * 16;
            u2 = (Float)(*p++) * scale;
            w2 = (Float)(*p++) * scale;
            cross = ((v1[1] - v0[1]) * (v2[2] - v1[2]) - (v1[2] - v0[2]) * (v2[1] - v1[1])) * sign;
            sign = -sign;
            if (0.0f > cross) {
                if (run == 0) {
                    MTD_VERTEX(o, v0, 0xE0000000, u0, w0);
                    o += MTX_STRIDE;
                    run++;
                }
                MTD_VERTEX(o, v1, 0xE0000000, u1, w1);
                o += MTX_STRIDE;
                run++;
            } else if (run != 0) {
                MTD_VERTEX(o, v1, 0xF0000000, u1, w1);
                o += MTX_STRIDE;
                run++;
                draw += run;
                run = 0;
            }
            p += skip;
            v0 = v1;
            v1 = v2;
            n--;
            u0 = u1; w0 = w1;
            u1 = u2; w1 = w2;
        } while (n != 0);
        if (run != 0) {
            MTD_VERTEX(o, v2, 0xF0000000, u2, w2);
            o += MTX_STRIDE;
            draw += run + 1;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}

/* 8C0479E8: njCnkSimpleMultiTextureEnv(m0, o0, o1, o2, strips, vbuf, flags, out): the environment-mapped strips of the set:
   the texture coordinates from the entry's words 10 and 11 (the normal), with the uv scroll (nj_flags bit 17) in this loop;
   without it the game's own form (njCnkSimpleMultiTextureEnvNoScroll) runs; returns the next block */
Uint32 *njCnkSimpleMultiTextureEnv(Float m0, Float o0, Float o1, Float o2, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 draw = 0, calc = 0;
    Sint32 n, run;
    Float *v0, *v1, *v2;
    Float sign, cross, su, sv;
    Uint32 fl = nj_flags;

    if ((fl & 0x20000) == 0)
        return njCnkSimpleMultiTextureEnvNoScroll(m0, o0, o1, o2, p, vbuf, flags, out);
    su = _nj_uv_scroll_u_ + 0.5f;
    sv = _nj_uv_scroll_v_ + 0.5f;
    do {
        n = *p++;
        v0 = vbuf + (*p++) * 16;
        p += 2;
        sign = 1.0f;
        if (fl & 0x80000000)
            sign = -1.0f;
        if (n < 0) {
            n = -n;
            sign = -sign;
        }
        v1 = vbuf + (*p++) * 16;
        p += 2;
        calc += n;
        n -= 2;
        run = 0;
        do {
            v2 = vbuf + (*p++) * 16;
            p += 2;
            cross = ((v1[1] - v0[1]) * (v2[2] - v1[2]) - (v1[2] - v0[2]) * (v2[1] - v1[1])) * sign;
            sign = -sign;
            if (0.0f > cross) {
                if (run == 0) {
                    MTE_VERTEX(o, v0, 0xE0000000, su, sv);
                    o += MTX_STRIDE;
                    run++;
                }
                MTE_VERTEX(o, v1, 0xE0000000, su, sv);
                o += MTX_STRIDE;
                run++;
            } else if (run != 0) {
                MTE_VERTEX(o, v1, 0xF0000000, su, sv);
                o += MTX_STRIDE;
                run++;
                draw += run;
                run = 0;
            }
            p += skip;
            v0 = v1;
            v1 = v2;
            n--;
        } while (n != 0);
        if (run != 0) {
            MTE_VERTEX(o, v2, 0xF0000000, su, sv);
            o += MTX_STRIDE;
            draw += run + 1;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}

/* 8C046744: njCnkSimpleMultiTextureDiffEnv(m0, m1, m2, m3, o0, o1, o2, strips, vbuf, flags, out): the environment strips of
   the set's diffuse form: the Env form's texture coordinates (the uv scroll, when nj_flags bit 17 is set, else 0.5) and the
   Diff form's colour words; returns the next block */
Uint32 *njCnkSimpleMultiTextureDiffEnv(Float m0, Float m1, Float m2, Float m3, Float o0, Float o1, Float o2, Sint16 *p,
                                       Float *vbuf, Sint32 flags, Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 draw = 0, calc = 0;
    Sint32 n, run;
    Float *v0, *v1, *v2;
    Float sign, cross, su = 0.5f, sv = 0.5f;
    Uint32 fl = nj_flags;

    if (fl & 0x20000) {
        su = _nj_uv_scroll_u_ + 0.5f;
        sv = _nj_uv_scroll_v_ + 0.5f;
    }
    do {
        n = *p++;
        v0 = vbuf + (*p++) * 16;
        p += 2;
        sign = 1.0f;
        if (fl & 0x80000000)
            sign = -1.0f;
        if (n < 0) {
            n = -n;
            sign = -sign;
        }
        v1 = vbuf + (*p++) * 16;
        p += 2;
        calc += n;
        n -= 2;
        run = 0;
        do {
            v2 = vbuf + (*p++) * 16;
            p += 2;
            cross = ((v1[1] - v0[1]) * (v2[2] - v1[2]) - (v1[2] - v0[2]) * (v2[1] - v1[1])) * sign;
            sign = -sign;
            if (0.0f > cross) {
                if (run == 0) {
                    MTDE_VERTEX(o, v0, 0xE0000000, su, sv);
                    o += MTX_STRIDE;
                    run++;
                }
                MTDE_VERTEX(o, v1, 0xE0000000, su, sv);
                o += MTX_STRIDE;
                run++;
            } else if (run != 0) {
                MTDE_VERTEX(o, v1, 0xF0000000, su, sv);
                o += MTX_STRIDE;
                run++;
                draw += run;
                run = 0;
            }
            p += skip;
            v0 = v1;
            v1 = v2;
            n--;
        } while (n != 0);
        if (run != 0) {
            MTDE_VERTEX(o, v2, 0xF0000000, su, sv);
            o += MTX_STRIDE;
            draw += run + 1;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}


/* the textured Clip's vertex: the blocks as MTX_BLOCKS, with the colour words the game's clip writes (the alpha times m0, the
   colour words plus o0, o1, o2) and no word 4 of the colour block (the entry's word 12) */
#define MTX_CLIP(A, E, H, U, V, M0, O0, O1, O2) MTX_BLOCKS(A, E, H, U, V, (E)[4] * (M0), (E)[5] + (O0), (E)[6] + (O1), (E)[7] + (O2))

/* the near-clip walk's test for a triangle: the cut when a vertex is not in front (zn not over 1.0), its cross product as 1.0
   then; the NearClip when a vertex is in front too and the triangle faces the viewer in view space (the determinant of the three
   view positions, times the sign, not below 0). The determinant's products are the game's (CNK_FMAC). */
#define MTX_DET(V0, V1, V2, DET, SIGN) { \
    Float p01_ = (V1)[0] * (V0)[9] - (V1)[9] * (V0)[0]; \
    Float q012_ = (V1)[8] * (V0)[0] - (V1)[0] * (V0)[8]; \
    Float r012_ = (V1)[9] * (V0)[8] - (V1)[8] * (V0)[9]; \
    DET = CNK_FMAC((V2)[0], r012_, CNK_FMAC((V2)[8], p01_, (V2)[9] * q012_)); \
    (void)(SIGN); \
}

/* 8C045B20: njCnkSimpleMultiTextureClip(scale, m0, o0, o1, o2, strips, vbuf, flags, out): njCnkSimpleMultiTexture with the near
   clip: a triangle with a vertex not in front ends the strip (as the plain form does for a triangle not facing the viewer), and
   one with a vertex in front that faces the viewer in view space is cut by the NearClip; returns the next block */
Uint32 *njCnkSimpleMultiTextureClip(Float scale, Float m0, Float o0, Float o1, Float o2, Sint16 *p, Float *vbuf, Sint32 flags,
                                    Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 draw = 0, calc = 0;
    Sint32 n, run;
    Float *v0, *v1, *v2;
    Float u0, w0, u1, w1, u2, w2;
    Float sign, cross, det;
    Uint32 fl = nj_flags;
    Sint32 cut;

    do {
        n = *p++;
        v0 = vbuf + (*p++) * 16;
        sign = 1.0f;
        if (fl & 0x80000000)
            sign = -1.0f;
        if (n < 0) {
            n = -n;
            sign = -sign;
        }
        calc += n;
        n -= 2;
        run = 0;
        u0 = (Float)(*p++) * scale;
        w0 = (Float)(*p++) * scale;
        v1 = vbuf + (*p++) * 16;
        u1 = (Float)(*p++) * scale;
        w1 = (Float)(*p++) * scale;
        do {
            v2 = vbuf + (*p++) * 16;
            u2 = (Float)(*p++) * scale;
            w2 = (Float)(*p++) * scale;
            cut = !(v0[0] > 1.0f) || !(v1[0] > 1.0f) || !(v2[0] > 1.0f);
            if (cut) {
                cross = 1.0f;
            } else {
                cross = ((v1[1] - v0[1]) * (v2[2] - v1[2]) - (v1[2] - v0[2]) * (v2[1] - v1[1])) * sign;
            }
            if (!(0.0f > cross)) {
                if (run != 0) {
                    MTX_CLIP(o, v1, 0xF0000000, u1, w1, m0, o0, o1, o2);
                    o += MTX_STRIDE;
                    run++;
                    draw += run;
                    run = 0;
                }
            } else {
                if (run == 0) {
                    MTX_CLIP(o, v0, 0xE0000000, u0, w0, m0, o0, o1, o2);
                    o += MTX_STRIDE;
                    run++;
                }
                MTX_CLIP(o, v1, 0xE0000000, u1, w1, m0, o0, o1, o2);
                o += MTX_STRIDE;
                run++;
            }
            if (cut && (!(1.0f > v0[0]) || !(1.0f > v1[0]) || !(1.0f > v2[0]))) {
                MTX_DET(v0, v1, v2, det, sign);
                if (!(0.0f > det * sign))
                    o = (Uint32)njCnkSimpleMultiTextureNearClip(u0, w0, u1, w1, u2, w2, m0, o0, o1, o2, v0, v1, v2,
                                                                (Uint32 *)o);
            }
            sign = -sign;
            n--;
            v0 = v1; u0 = u1; w0 = w1;
            p += skip;
            v1 = v2; u1 = u2; w1 = w2;
        } while (n != 0);
        if (run != 0) {
            MTX_CLIP(o, v2, 0xF0000000, u2, w2, m0, o0, o1, o2);
            o += MTX_STRIDE;
            draw += run + 1;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}

/* 8C0462CC: njCnkSimpleMultiTextureDiffClip(scale, m0, m1, m2, m3, o0, o1, o2, strips, vbuf, flags, out): njCnkSimpleMultiTextureDiff
   with the near clip (the walk of njCnkSimpleMultiTextureClip, the Diff vertices); returns the next block */
Uint32 *njCnkSimpleMultiTextureDiffClip(Float scale, Float m0, Float m1, Float m2, Float m3, Float o0, Float o1, Float o2,
                                        Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 draw = 0, calc = 0;
    Sint32 n, run;
    Float *v0, *v1, *v2;
    Float u0, w0, u1, w1, u2, w2;
    Float sign, cross, det;
    Uint32 fl = nj_flags;
    Sint32 cut;

    do {
        n = *p++;
        v0 = vbuf + (*p++) * 16;
        sign = 1.0f;
        if (fl & 0x80000000)
            sign = -1.0f;
        if (n < 0) {
            n = -n;
            sign = -sign;
        }
        calc += n;
        n -= 2;
        run = 0;
        u0 = (Float)(*p++) * scale;
        w0 = (Float)(*p++) * scale;
        v1 = vbuf + (*p++) * 16;
        u1 = (Float)(*p++) * scale;
        w1 = (Float)(*p++) * scale;
        do {
            v2 = vbuf + (*p++) * 16;
            u2 = (Float)(*p++) * scale;
            w2 = (Float)(*p++) * scale;
            cut = !(v0[0] > 1.0f) || !(v1[0] > 1.0f) || !(v2[0] > 1.0f);
            if (cut) {
                cross = 1.0f;
            } else {
                cross = ((v1[1] - v0[1]) * (v2[2] - v1[2]) - (v1[2] - v0[2]) * (v2[1] - v1[1])) * sign;
            }
            if (!(0.0f > cross)) {
                if (run != 0) {
                    MTD_VERTEX(o, v1, 0xF0000000, u1, w1);
                    o += MTX_STRIDE;
                    run++;
                    draw += run;
                    run = 0;
                }
            } else {
                if (run == 0) {
                    MTD_VERTEX(o, v0, 0xE0000000, u0, w0);
                    o += MTX_STRIDE;
                    run++;
                }
                MTD_VERTEX(o, v1, 0xE0000000, u1, w1);
                o += MTX_STRIDE;
                run++;
            }
            if (cut && (!(1.0f > v0[0]) || !(1.0f > v1[0]) || !(1.0f > v2[0]))) {
                MTX_DET(v0, v1, v2, det, sign);
                if (!(0.0f > det * sign))
                    o = (Uint32)njCnkSimpleMultiTextureDiffNearClip(u0, w0, u1, w1, u2, w2, m0, m1, m2, m3, o0, o1, o2, v0, v1,
                                                                    v2, (Uint32 *)o);
            }
            sign = -sign;
            n--;
            v0 = v1; u0 = u1; w0 = w1;
            p += skip;
            v1 = v2; u1 = u2; w1 = w2;
        } while (n != 0);
        if (run != 0) {
            MTD_VERTEX(o, v2, 0xF0000000, u2, w2);
            o += MTX_STRIDE;
            draw += run + 1;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}

/* 8C046AC4: njCnkSimpleMultiTextureDiffEnvClip(m0, m1, m2, m3, o0, o1, o2, strips, vbuf, flags, out): njCnkSimpleMultiTextureDiffEnv
   with the near clip (the environment walk: no texture coordinates from the strip; the uv scroll inline, else 0.5); returns the
   next block */
Uint32 *njCnkSimpleMultiTextureDiffEnvClip(Float m0, Float m1, Float m2, Float m3, Float o0, Float o1, Float o2, Sint16 *p,
                                           Float *vbuf, Sint32 flags, Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 draw = 0, calc = 0;
    Sint32 n, run;
    Float *v0, *v1, *v2;
    Float sign, cross, det, su = 0.5f, sv = 0.5f;
    Uint32 fl = nj_flags;
    Sint32 cut;

    if (fl & 0x20000) {
        su = _nj_uv_scroll_u_ + 0.5f;
        sv = _nj_uv_scroll_v_ + 0.5f;
    }
    do {
        n = *p++;
        v0 = vbuf + (*p++) * 16;
        p += 2;
        sign = 1.0f;
        if (fl & 0x80000000)
            sign = -1.0f;
        if (n < 0) {
            n = -n;
            sign = -sign;
        }
        v1 = vbuf + (*p++) * 16;
        p += 2;
        calc += n;
        n -= 2;
        run = 0;
        do {
            v2 = vbuf + (*p++) * 16;
            p += 2;
            cut = !(v0[0] > 1.0f) || !(v1[0] > 1.0f) || !(v2[0] > 1.0f);
            if (cut) {
                cross = 1.0f;
            } else {
                cross = ((v1[1] - v0[1]) * (v2[2] - v1[2]) - (v1[2] - v0[2]) * (v2[1] - v1[1])) * sign;
            }
            if (!(0.0f > cross)) {
                if (run != 0) {
                    MTDE_VERTEX(o, v1, 0xF0000000, su, sv);
                    o += MTX_STRIDE;
                    run++;
                    draw += run;
                    run = 0;
                }
            } else {
                if (run == 0) {
                    MTDE_VERTEX(o, v0, 0xE0000000, su, sv);
                    o += MTX_STRIDE;
                    run++;
                }
                MTDE_VERTEX(o, v1, 0xE0000000, su, sv);
                o += MTX_STRIDE;
                run++;
            }
            if (cut && (!(1.0f > v0[0]) || !(1.0f > v1[0]) || !(1.0f > v2[0]))) {
                MTX_DET(v0, v1, v2, det, sign);
                if (!(0.0f > det * sign))
                    o = (Uint32)njCnkSimpleMultiTextureDiffEnvNearClip(m0, m1, m2, m3, o0, o1, o2, v0, v1, v2, (Uint32 *)o);
            }
            sign = -sign;
            n--;
            p += skip;
            v0 = v1;
            v1 = v2;
        } while (n != 0);
        if (run != 0) {
            MTDE_VERTEX(o, v2, 0xF0000000, su, sv);
            o += MTX_STRIDE;
            draw += run + 1;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}

/* 8C047F54: njCnkSimpleMultiTextureEnvClip(m0, o0, o1, o2, strips, vbuf, flags, out): njCnkSimpleMultiTextureEnv with the near
   clip (the uv scroll inline, else 0.5: the game's form has no tail call to the no-scroll routine); returns the next block */
Uint32 *njCnkSimpleMultiTextureEnvClip(Float m0, Float o0, Float o1, Float o2, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 draw = 0, calc = 0;
    Sint32 n, run;
    Float *v0, *v1, *v2;
    Float sign, cross, det, su = 0.5f, sv = 0.5f;
    Uint32 fl = nj_flags;
    Sint32 cut;

    if (fl & 0x20000) {
        su = _nj_uv_scroll_u_ + 0.5f;
        sv = _nj_uv_scroll_v_ + 0.5f;
    }
    do {
        n = *p++;
        v0 = vbuf + (*p++) * 16;
        p += 2;
        sign = 1.0f;
        if (fl & 0x80000000)
            sign = -1.0f;
        if (n < 0) {
            n = -n;
            sign = -sign;
        }
        v1 = vbuf + (*p++) * 16;
        p += 2;
        calc += n;
        n -= 2;
        run = 0;
        do {
            v2 = vbuf + (*p++) * 16;
            p += 2;
            cut = !(v0[0] > 1.0f) || !(v1[0] > 1.0f) || !(v2[0] > 1.0f);
            if (cut) {
                cross = 1.0f;
            } else {
                cross = ((v1[1] - v0[1]) * (v2[2] - v1[2]) - (v1[2] - v0[2]) * (v2[1] - v1[1])) * sign;
            }
            if (!(0.0f > cross)) {
                if (run != 0) {
                    MTE_VERTEX(o, v1, 0xF0000000, su, sv);
                    o += MTX_STRIDE;
                    run++;
                    draw += run;
                    run = 0;
                }
            } else {
                if (run == 0) {
                    MTE_VERTEX(o, v0, 0xE0000000, su, sv);
                    o += MTX_STRIDE;
                    run++;
                }
                MTE_VERTEX(o, v1, 0xE0000000, su, sv);
                o += MTX_STRIDE;
                run++;
            }
            if (cut && (!(1.0f > v0[0]) || !(1.0f > v1[0]) || !(1.0f > v2[0]))) {
                MTX_DET(v0, v1, v2, det, sign);
                if (!(0.0f > det * sign))
                    o = (Uint32)njCnkSimpleMultiTextureEnvNearClip(m0, o0, o1, o2, v0, v1, v2, (Uint32 *)o);
            }
            sign = -sign;
            n--;
            p += skip;
            v0 = v1;
            v1 = v2;
        } while (n != 0);
        if (run != 0) {
            MTE_VERTEX(o, v2, 0xF0000000, su, sv);
            o += MTX_STRIDE;
            draw += run + 1;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}

/* 8C047D18: njCnkSimpleMultiTextureEnvNoScroll(m0, o0, o1, o2, strips, vbuf, flags, out): njCnkSimpleMultiTextureEnv's no-scroll
   form (nj_flags bit 17 clear: the texture coordinates at 0.5 and the normal's), the skip words after each vertex of a strip but
   its last. Returns the next block. */
Uint32 *njCnkSimpleMultiTextureEnvNoScroll(Float m0, Float o0, Float o1, Float o2, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 draw = 0, calc = 0;
    Sint32 n, run;
    Float *v0, *v1, *v2;
    Float sign, cross, su, sv;
    Uint32 fl = nj_flags;

    su = 0.5f;
    sv = 0.5f;
    do {
        n = *p++;
        v0 = vbuf + (*p++) * 16;
        p += 2;
        sign = 1.0f;
        if (fl & 0x80000000)
            sign = -1.0f;
        if (n < 0) {
            n = -n;
            sign = -sign;
        }
        v1 = vbuf + (*p++) * 16;
        p += 2;
        calc += n;
        n -= 2;
        run = 0;
        do {
            v2 = vbuf + (*p++) * 16;
            p += 2;
            cross = ((v1[1] - v0[1]) * (v2[2] - v1[2]) - (v1[2] - v0[2]) * (v2[1] - v1[1])) * sign;
            sign = -sign;
            if (0.0f > cross) {
                if (run == 0) {
                    MTE0_VERTEX(o, v0, 0xE0000000, su, sv);
                    o += MTX_STRIDE;
                    run++;
                }
                MTE0_VERTEX(o, v1, 0xE0000000, su, sv);
                o += MTX_STRIDE;
                run++;
            } else if (run != 0) {
                MTE0_VERTEX(o, v1, 0xF0000000, su, sv);
                o += MTX_STRIDE;
                run++;
                draw += run;
                run = 0;
            }
            n--;
            if (n != 0)
                p += skip;
            v0 = v1;
            v1 = v2;
        } while (n != 0);
        if (run != 0) {
            MTE0_VERTEX(o, v2, 0xF0000000, su, sv);
            o += MTX_STRIDE;
            draw += run + 1;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}
