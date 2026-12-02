/* nj_cnk_simple_mpoly.c: the Simple multi-light chunk model's polygon strips: njCnkSimpleMultiPolygon (plain) and its Clip,
   the environment-mapped ones njCnkSimpleMultiPolygonDiffEnv (diffuse colour, uv from the normal) and njCnkSimpleMultiPolygonEnv
   (ambient colour), and the near-clipped forms DiffEnvClip and EnvClip. The screen-vertex buffer's entries are 64 bytes (16
   floats): word 0 zn, 1 and 2 screen x and y, 3 1/zn, 4 to 7 the colour words (alpha, r, g, b, as nj_cnk_mpoly.c's), 8 and 9
   the view-space x and y (the near clip's facing test), 10 and 11 the normal's x and y (the uv of the environment forms),
   the rest junk. A strip is walked as triangles (vertex k - 2, k - 1, k) with the Simple single-light walker's culling (the
   count's sign, alternating each triangle, nj_flags bit 31; a triangle faces the viewer when its screen cross product, times
   the sign, is below 0). The plain forms write one 32-byte block a vertex: the header, x, y, 1/zn as they are, and the colour
   times the material plus the offset (the floats the callers pass in fr4 to fr10). The environment forms write a pair of
   blocks a vertex (64 bytes): see DE_BLOCK and EN_BLOCK. The Clip forms cut a triangle with a vertex not in front (zn not
   over 1.0) through the game's NearClip routines; the frame's counts grow as the Simple walker's. */
#include "sdk.h"
#include "nj_cnk_multi.h"
#include "nj_cnk_simple_mnclip.h"

/* the block of the entry E under the header H at the store-queue address A (the colour factors m0 to m3, offsets o0 to o2
   in the caller's variables); A moves on */
#define SMP_BLOCK(A, E, H) { \
    volatile Uint32 *x_ = (volatile Uint32 *)SQ_PTR(A); \
    x_[0] = (H); x_[1] = ((Uint32 *)(E))[1]; x_[2] = ((Uint32 *)(E))[2]; x_[3] = ((Uint32 *)(E))[3]; \
    x_[4] = cnk_bits(cnk_float(((Uint32 *)(E))[4]) * m0); \
    x_[5] = cnk_bits(cnk_float(((Uint32 *)(E))[5]) * m1 + o0); \
    x_[6] = cnk_bits(cnk_float(((Uint32 *)(E))[6]) * m2 + o1); \
    x_[7] = cnk_bits(cnk_float(((Uint32 *)(E))[7]) * m3 + o2); \
    SQ_SEND(x_); \
    (A) += 32; \
}

/* 8C043EB4: njCnkSimpleMultiPolygon(m0, m1, m2, m3, o0, o1, o2, strips, vbuf, flags, out): the facing triangles of the strips
   (flags & 0x3FFF of them) as blocks; returns the next block. The frame's drawn count grows by the blocks, its calculated
   one by the strips' vertices. */
Uint32 *njCnkSimpleMultiPolygon(Float m0, Float m1, Float m2, Float m3, Float o0, Float o1, Float o2, Sint16 *p, Float *vbuf,
                                Sint32 flags, Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 draw = 0, calc = 0;
    Sint32 n, run;
    Float *v0, *v1, *v2;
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
        v1 = vbuf + (*p++) * 16;
        calc += n;
        n -= 2;
        run = 0;
        do {
            v2 = vbuf + (*p++) * 16;
            cross = ((v1[1] - v0[1]) * (v2[2] - v1[2]) - (v1[2] - v0[2]) * (v2[1] - v1[1])) * sign;
            if (0.0f > cross) {
                if (run == 0) {
                    SMP_BLOCK(o, v0, 0xE0000000);
                    run++;
                }
                SMP_BLOCK(o, v1, 0xE0000000);
                run++;
            } else if (run != 0) {
                run++;
                SMP_BLOCK(o, v1, 0xF0000000);
                draw += run;
                run = 0;
            }
            sign = -sign;
            n--;
            v0 = v1;
            p += skip;
            v1 = v2;
        } while (n != 0);
        if (run != 0) {
            SMP_BLOCK(o, v2, 0xF0000000);
            draw += run + 1;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}


/* 8C044090: njCnkSimpleMultiPolygonClip(m0, m1, m2, m3, o0, o1, o2, strips, vbuf, flags, out): the strips with the near clip.
   A triangle with a vertex not in front (zn not over 1.0) is not culled: it ends the strip being written (its middle vertex
   with the end header), and when a vertex is in front too and the triangle faces the viewer in view space (the determinant of
   the three view positions, times the sign, not below 0) it is cut by NearClip. The others are as njCnkSimpleMultiPolygon's. */
Uint32 *njCnkSimpleMultiPolygonClip(Float m0, Float m1, Float m2, Float m3, Float o0, Float o1, Float o2, Sint16 *p, Float *vbuf,
                                    Sint32 flags, Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 draw = 0, calc = 0;
    Sint32 n, run;
    Float *v0, *v1, *v2;
    Float sign, cross, det, p01, q012, r012;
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
        v1 = vbuf + (*p++) * 16;
        calc += n;
        n -= 2;
        run = 0;
        do {
            v2 = vbuf + (*p++) * 16;
            cut = !(v0[0] > 1.0f) || !(v1[0] > 1.0f) || !(v2[0] > 1.0f);
            if (cut) {
                cross = 1.0f;
            } else {
                cross = ((v1[1] - v0[1]) * (v2[2] - v1[2]) - (v1[2] - v0[2]) * (v2[1] - v1[1])) * sign;
            }
            if (!(0.0f > cross)) {
                if (run != 0) {
                    run++;
                    SMP_BLOCK(o, v1, 0xF0000000);
                    draw += run;
                    run = 0;
                }
            } else {
                if (run == 0) {
                    SMP_BLOCK(o, v0, 0xE0000000);
                    run++;
                }
                SMP_BLOCK(o, v1, 0xE0000000);
                run++;
            }
            if (cut && (!(1.0f > v0[0]) || !(1.0f > v1[0]) || !(1.0f > v2[0]))) {
                /* the determinant as the listing has it: the fused products are CNK_FMAC's */
                p01 = v1[0] * v0[9] - v1[9] * v0[0];
                q012 = v1[8] * v0[0] - v1[0] * v0[8];
                r012 = v1[9] * v0[8] - v1[8] * v0[9];
                det = CNK_FMAC(v2[0], r012, CNK_FMAC(v2[8], p01, v2[9] * q012));
                if (!(0.0f > det * sign))
                    o = (Uint32)njCnkSimpleMultiPolygonNearClip(m0, m1, m2, m3, o0, o1, o2, v0, v1, v2, (Uint32 *)o);
            }
            sign = -sign;
            n--;
            v0 = v1;
            p += skip;
            v1 = v2;
        } while (n != 0);
        if (run != 0) {
            SMP_BLOCK(o, v2, 0xF0000000);
            draw += run + 1;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}

/* the environment-mapped vertex's block pair: 64 bytes at the store queue A. The first 32 bytes: header H, screen x, y, 1/zn,
   and the texture coordinates u = 0.5 * the normal's word 10 + U, v = 0.5 * word 11 + V (the scroll or 0.5); words 6 and 7
   are not written. The second: the colours (word 8 the alpha times m0, 9 to 11 the colour words times m1, m2, m3 plus o0, o1,
   o2), word 12 not written, words 13 to 15 as they are. A moves on by 64. */
#define DE_BLOCK(A, E, H, U, V) { \
    volatile Uint32 *x_ = (volatile Uint32 *)SQ_PTR(A); \
    x_[0] = (H); x_[1] = ((Uint32 *)(E))[1]; x_[2] = ((Uint32 *)(E))[2]; x_[3] = ((Uint32 *)(E))[3]; \
    x_[4] = cnk_bits(CNK_FMAC(0.5f, (E)[10], (U))); \
    x_[5] = cnk_bits(CNK_FMAC(0.5f, (E)[11], (V))); \
    SQ_SEND(x_); \
    x_ = (volatile Uint32 *)SQ_PTR((A) + 32); \
    x_[0] = cnk_bits(cnk_float(((Uint32 *)(E))[4]) * m0); \
    x_[1] = cnk_bits(cnk_float(((Uint32 *)(E))[5]) * m1 + o0); \
    x_[2] = cnk_bits(cnk_float(((Uint32 *)(E))[6]) * m2 + o1); \
    x_[3] = cnk_bits(cnk_float(((Uint32 *)(E))[7]) * m3 + o2); \
    x_[5] = ((Uint32 *)(E))[13]; x_[6] = ((Uint32 *)(E))[14]; x_[7] = ((Uint32 *)(E))[15]; \
    SQ_SEND(x_); \
    (A) += 64; \
}

/* the scroll: the uv offsets of the environment forms, U and V (the scroll plus 0.5 when nj_flags bit 17 is set, else 0.5) */
#define MP_UV(U, V) { \
    (U) = 0.5f; (V) = 0.5f; \
    if (nj_flags & 0x20000) { (U) = _nj_uv_scroll_u_ + 0.5f; (V) = _nj_uv_scroll_v_ + 0.5f; } \
}

extern Float _nj_uv_scroll_u_;              /* 8C0DA498 */
extern Float _nj_uv_scroll_v_;              /* 8C0DA49C */

/* 8C0443E4: njCnkSimpleMultiPolygonDiffEnv(m0, m1, m2, m3, o0, o1, o2, strips, vbuf, flags, out): the facing triangles of
   the environment-mapped strips, each vertex a block pair (DE_BLOCK); returns the next block */
Uint32 *njCnkSimpleMultiPolygonDiffEnv(Float m0, Float m1, Float m2, Float m3, Float o0, Float o1, Float o2, Sint16 *p, Float *vbuf,
                                       Sint32 flags, Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 draw = 0, calc = 0;
    Sint32 n, run;
    Float *v0, *v1, *v2;
    Float sign, cross, u, v;

    MP_UV(u, v);
    do {
        n = *p++;
        v0 = vbuf + (*p++) * 16;
        sign = 1.0f;
        if (nj_flags & 0x80000000)
            sign = -1.0f;
        if (n < 0) {
            n = -n;
            sign = -sign;
        }
        v1 = vbuf + (*p++) * 16;
        calc += n;
        n -= 2;
        run = 0;
        do {
            v2 = vbuf + (*p++) * 16;
            cross = ((v1[1] - v0[1]) * (v2[2] - v1[2]) - (v1[2] - v0[2]) * (v2[1] - v1[1])) * sign;
            if (0.0f > cross) {
                if (run == 0) {
                    DE_BLOCK(o, v0, 0xE0000000, u, v);
                    run++;
                }
                DE_BLOCK(o, v1, 0xE0000000, u, v);
                run++;
            } else if (run != 0) {
                run++;
                DE_BLOCK(o, v1, 0xF0000000, u, v);
                draw += run;
                run = 0;
            }
            sign = -sign;
            n--;
            v0 = v1;
            p += skip;
            v1 = v2;
        } while (n != 0);
        if (run != 0) {
            DE_BLOCK(o, v2, 0xF0000000, u, v);
            draw += run + 1;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}


/* 8C044764: njCnkSimpleMultiPolygonDiffEnvClip(m0, m1, m2, m3, o0, o1, o2, strips, vbuf, flags, out): njCnkSimpleMultiPolygonDiffEnv
   with the near clip, as njCnkSimpleMultiPolygonClip's walk (a triangle with a vertex not in front ends the strip; one in front
   and facing is cut by the NearClip above) */
Uint32 *njCnkSimpleMultiPolygonDiffEnvClip(Float m0, Float m1, Float m2, Float m3, Float o0, Float o1, Float o2, Sint16 *p,
                                           Float *vbuf, Sint32 flags, Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 draw = 0, calc = 0;
    Sint32 n, run;
    Float *v0, *v1, *v2;
    Float sign, cross, det, p01, q012, r012, u, v;
    Sint32 cut;

    MP_UV(u, v);
    do {
        n = *p++;
        v0 = vbuf + (*p++) * 16;
        sign = 1.0f;
        if (nj_flags & 0x80000000)
            sign = -1.0f;
        if (n < 0) {
            n = -n;
            sign = -sign;
        }
        v1 = vbuf + (*p++) * 16;
        calc += n;
        n -= 2;
        run = 0;
        do {
            v2 = vbuf + (*p++) * 16;
            cut = !(v0[0] > 1.0f) || !(v1[0] > 1.0f) || !(v2[0] > 1.0f);
            if (cut) {
                cross = 1.0f;
            } else {
                cross = ((v1[1] - v0[1]) * (v2[2] - v1[2]) - (v1[2] - v0[2]) * (v2[1] - v1[1])) * sign;
            }
            if (!(0.0f > cross)) {
                if (run != 0) {
                    run++;
                    DE_BLOCK(o, v1, 0xF0000000, u, v);
                    draw += run;
                    run = 0;
                }
            } else {
                if (run == 0) {
                    DE_BLOCK(o, v0, 0xE0000000, u, v);
                    run++;
                }
                DE_BLOCK(o, v1, 0xE0000000, u, v);
                run++;
            }
            if (cut && (!(1.0f > v0[0]) || !(1.0f > v1[0]) || !(1.0f > v2[0]))) {
                p01 = v1[0] * v0[9] - v1[9] * v0[0];
                q012 = v1[8] * v0[0] - v1[0] * v0[8];
                r012 = v1[9] * v0[8] - v1[8] * v0[9];
                det = CNK_FMAC(v2[0], r012, CNK_FMAC(v2[8], p01, v2[9] * q012));
                if (!(0.0f > det * sign))
                    o = (Uint32)njCnkSimpleMultiTextureDiffEnvNearClip(m0, m1, m2, m3, o0, o1, o2, v0, v1, v2, (Uint32 *)o);
            }
            sign = -sign;
            n--;
            v0 = v1;
            p += skip;
            v1 = v2;
        } while (n != 0);
        if (run != 0) {
            DE_BLOCK(o, v2, 0xF0000000, u, v);
            draw += run + 1;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}

/* the ambient form of the block pair (Env, EnvClip): as DE_BLOCK, with the colour words 8 to 11 the alpha times m0 and the
   colour words each plus o0, o1, o2 (no diffuse factor) */
#define EN_BLOCK(A, E, H, U, V) { \
    volatile Uint32 *x_ = (volatile Uint32 *)SQ_PTR(A); \
    x_[0] = (H); x_[1] = ((Uint32 *)(E))[1]; x_[2] = ((Uint32 *)(E))[2]; x_[3] = ((Uint32 *)(E))[3]; \
    x_[4] = cnk_bits(CNK_FMAC(0.5f, (E)[10], (U))); \
    x_[5] = cnk_bits(CNK_FMAC(0.5f, (E)[11], (V))); \
    SQ_SEND(x_); \
    x_ = (volatile Uint32 *)SQ_PTR((A) + 32); \
    x_[0] = cnk_bits(cnk_float(((Uint32 *)(E))[4]) * m0); \
    x_[1] = cnk_bits(cnk_float(((Uint32 *)(E))[5]) + o0); \
    x_[2] = cnk_bits(cnk_float(((Uint32 *)(E))[6]) + o1); \
    x_[3] = cnk_bits(cnk_float(((Uint32 *)(E))[7]) + o2); \
    x_[5] = ((Uint32 *)(E))[13]; x_[6] = ((Uint32 *)(E))[14]; x_[7] = ((Uint32 *)(E))[15]; \
    SQ_SEND(x_); \
    (A) += 64; \
}

/* the no-scroll form's block pair: as EN_BLOCK, but the colour block's word 4 is the entry's word 12 (the game writes it) */
#define EN0_BLOCK(A, E, H, U, V) { \
    volatile Uint32 *x_ = (volatile Uint32 *)SQ_PTR(A); \
    x_[0] = (H); x_[1] = ((Uint32 *)(E))[1]; x_[2] = ((Uint32 *)(E))[2]; x_[3] = ((Uint32 *)(E))[3]; \
    x_[4] = cnk_bits(CNK_FMAC(0.5f, (E)[10], (U))); \
    x_[5] = cnk_bits(CNK_FMAC(0.5f, (E)[11], (V))); \
    SQ_SEND(x_); \
    x_ = (volatile Uint32 *)SQ_PTR((A) + 32); \
    x_[0] = cnk_bits(cnk_float(((Uint32 *)(E))[4]) * m0); \
    x_[1] = cnk_bits(cnk_float(((Uint32 *)(E))[5]) + o0); \
    x_[2] = cnk_bits(cnk_float(((Uint32 *)(E))[6]) + o1); \
    x_[3] = cnk_bits(cnk_float(((Uint32 *)(E))[7]) + o2); \
    x_[4] = ((Uint32 *)(E))[12]; x_[5] = ((Uint32 *)(E))[13]; x_[6] = ((Uint32 *)(E))[14]; x_[7] = ((Uint32 *)(E))[15]; \
    SQ_SEND(x_); \
    (A) += 64; \
}


/* 8C044EDC: njCnkSimpleMultiPolygonEnvNoScroll(m0, o0, o1, o2, strips, vbuf, flags, out): njCnkSimpleMultiPolygonEnv's no-scroll form
   (nj_flags bit 17 clear: the uv at 0.5, which the game's fmul and fadd give exactly as the 0.5 times the normal plus 0.5 here); the
   skip words follow each vertex of a strip but its last. Returns the next block. */
Uint32 *njCnkSimpleMultiPolygonEnvNoScroll(Float m0, Float o0, Float o1, Float o2, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 draw = 0, calc = 0;
    Sint32 n, run;
    Float *v0, *v1, *v2;
    Float sign, cross, u, v;

    u = 0.5f;
    v = 0.5f;
    do {
        n = *p++;
        v0 = vbuf + (*p++) * 16;
        sign = 1.0f;
        if (nj_flags & 0x80000000)
            sign = -1.0f;
        if (n < 0) {
            n = -n;
            sign = -sign;
        }
        v1 = vbuf + (*p++) * 16;
        calc += n;
        n -= 2;
        run = 0;
        do {
            v2 = vbuf + (*p++) * 16;
            cross = ((v1[1] - v0[1]) * (v2[2] - v1[2]) - (v1[2] - v0[2]) * (v2[1] - v1[1])) * sign;
            if (0.0f > cross) {
                if (run == 0) {
                    EN0_BLOCK(o, v0, 0xE0000000, u, v);
                    run++;
                }
                EN0_BLOCK(o, v1, 0xE0000000, u, v);
                run++;
            } else if (run != 0) {
                run++;
                EN0_BLOCK(o, v1, 0xF0000000, u, v);
                draw += run;
                run = 0;
            }
            sign = -sign;
            n--;
            v0 = v1;
            if (n != 0)
                p += skip;
            v1 = v2;
        } while (n != 0);
        if (run != 0) {
            EN0_BLOCK(o, v2, 0xF0000000, u, v);
            draw += run + 1;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}



/* 8C044BB4: njCnkSimpleMultiPolygonEnv(m0, o0, o1, o2, strips, vbuf, flags, out): the environment-mapped strips with the uv
   scroll (nj_flags bit 17 set; else the game's no-scroll form); the facing triangles, each vertex a block pair (EN_BLOCK) */
Uint32 *njCnkSimpleMultiPolygonEnv(Float m0, Float o0, Float o1, Float o2, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 draw = 0, calc = 0;
    Sint32 n, run;
    Float *v0, *v1, *v2;
    Float sign, cross, u, v;

    if (!(nj_flags & 0x20000))
        return njCnkSimpleMultiPolygonEnvNoScroll(m0, o0, o1, o2, p, vbuf, flags, out);
    u = _nj_uv_scroll_u_ + 0.5f;
    v = _nj_uv_scroll_v_ + 0.5f;
    do {
        n = *p++;
        v0 = vbuf + (*p++) * 16;
        sign = 1.0f;
        if (nj_flags & 0x80000000)
            sign = -1.0f;
        if (n < 0) {
            n = -n;
            sign = -sign;
        }
        v1 = vbuf + (*p++) * 16;
        calc += n;
        n -= 2;
        run = 0;
        do {
            v2 = vbuf + (*p++) * 16;
            cross = ((v1[1] - v0[1]) * (v2[2] - v1[2]) - (v1[2] - v0[2]) * (v2[1] - v1[1])) * sign;
            if (0.0f > cross) {
                if (run == 0) {
                    EN_BLOCK(o, v0, 0xE0000000, u, v);
                    run++;
                }
                EN_BLOCK(o, v1, 0xE0000000, u, v);
                run++;
            } else if (run != 0) {
                run++;
                EN_BLOCK(o, v1, 0xF0000000, u, v);
                draw += run;
                run = 0;
            }
            sign = -sign;
            n--;
            v0 = v1;
            p += skip;
            v1 = v2;
        } while (n != 0);
        if (run != 0) {
            EN_BLOCK(o, v2, 0xF0000000, u, v);
            draw += run + 1;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}


/* 8C045114: njCnkSimpleMultiPolygonEnvClip(m0, o0, o1, o2, strips, vbuf, flags, out): njCnkSimpleMultiPolygonEnv with the near
   clip (the walk of njCnkSimpleMultiPolygonDiffEnvClip, the ambient blocks; the uv scroll is inline, as in the Env routine's) */
Uint32 *njCnkSimpleMultiPolygonEnvClip(Float m0, Float o0, Float o1, Float o2, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 draw = 0, calc = 0;
    Sint32 n, run;
    Float *v0, *v1, *v2;
    Float sign, cross, det, p01, q012, r012, u, v;
    Sint32 cut;

    MP_UV(u, v);
    do {
        n = *p++;
        v0 = vbuf + (*p++) * 16;
        sign = 1.0f;
        if (nj_flags & 0x80000000)
            sign = -1.0f;
        if (n < 0) {
            n = -n;
            sign = -sign;
        }
        v1 = vbuf + (*p++) * 16;
        calc += n;
        n -= 2;
        run = 0;
        do {
            v2 = vbuf + (*p++) * 16;
            cut = !(v0[0] > 1.0f) || !(v1[0] > 1.0f) || !(v2[0] > 1.0f);
            if (cut) {
                cross = 1.0f;
            } else {
                cross = ((v1[1] - v0[1]) * (v2[2] - v1[2]) - (v1[2] - v0[2]) * (v2[1] - v1[1])) * sign;
            }
            if (!(0.0f > cross)) {
                if (run != 0) {
                    run++;
                    EN_BLOCK(o, v1, 0xF0000000, u, v);
                    draw += run;
                    run = 0;
                }
            } else {
                if (run == 0) {
                    EN_BLOCK(o, v0, 0xE0000000, u, v);
                    run++;
                }
                EN_BLOCK(o, v1, 0xE0000000, u, v);
                run++;
            }
            if (cut && (!(1.0f > v0[0]) || !(1.0f > v1[0]) || !(1.0f > v2[0]))) {
                p01 = v1[0] * v0[9] - v1[9] * v0[0];
                q012 = v1[8] * v0[0] - v1[0] * v0[8];
                r012 = v1[9] * v0[8] - v1[8] * v0[9];
                det = CNK_FMAC(v2[0], r012, CNK_FMAC(v2[8], p01, v2[9] * q012));
                if (!(0.0f > det * sign))
                    o = (Uint32)njCnkSimpleMultiTextureEnvNearClip(m0, o0, o1, o2, v0, v1, v2, (Uint32 *)o);
            }
            sign = -sign;
            n--;
            v0 = v1;
            p += skip;
            v1 = v2;
        } while (n != 0);
        if (run != 0) {
            EN_BLOCK(o, v2, 0xF0000000, u, v);
            draw += run + 1;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}
