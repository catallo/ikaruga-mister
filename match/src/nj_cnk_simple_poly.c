/* nj_cnk_simple_poly.c: the Simple chunk model's polygon strips (the polygon family of nj_cnk_simple_*.c): the plain strips
   njCnkSimplePolygon, the near-clipped ones njCnkSimplePolygonClip, the coloured (D8) ones njCnkSimplePolygonD8 and its
   double-sided form njCnkSimplePolygonD8Db, the near-clipped double-sided coloured ones njCnkSimplePolygonD8DbClip, and the
   environment-mapped double-sided coloured ones njCnkSimplePolygonD8EnvDb. A strip is walked as triangles (vertex k - 2,
   k - 1, k); the winding (the count's sign, alternating each triangle, and nj_flags bit 31) and the screen-space cross
   product decide whether a triangle faces the viewer (the plain and clipped ones; the Db ones write every triangle).
   A block is 32 bytes at the store queue: word 0 the header (0xE0000000 an open strip's vertex, 0xF0000000 its last), 1 to 3
   the entry's x, y, 1/zn; the polygon routines put the intensity plus the ambient (at least the ambient) at 6 and the
   specular at 7, the D8 ones the colour word (vertex word 4) and the specular word (5) as they are; the environment ones
   put u and v (0.5 * the normal + the uv offset) at 4 and 5, and the colour and specular as in D8. The frame's polygon counts
   (drawn: the blocks written; calculated: the strips' vertices) grow. */
#include "sdk.h"
#include "nj_cnk_simple_pa.h"

extern Float _nj_uv_scroll_u_;              /* 8C0DA498 */
extern Float _nj_uv_scroll_v_;              /* 8C0DA49C */

/* the near clip of a double-sided coloured triangle (the game's own routine, 8C04A1A0): the triangle's three entries, the
   queue at out */
Uint32 *njCnkSimplePolygonD8DbNearClip(Float *a, Float *b, Float *c, Uint32 *out);

/* the polygon block of the entry e: header h, intensity + ambient, at the store-queue address a; a moves on */
#define SPBLOCK(A, E, H, AMB) { \
    volatile Uint32 *x_ = SQ_PTR(A); \
    Float w_ = (E)[4] + (AMB); \
    if ((AMB) > w_) \
        w_ = (AMB); \
    x_[0] = (H); x_[1] = cnk_bits((E)[1]); x_[2] = cnk_bits((E)[2]); x_[3] = cnk_bits((E)[3]); \
    x_[6] = cnk_bits(w_); x_[7] = cnk_bits((E)[5]); \
    SQ_SEND(x_); \
    (A) += 32; \
}

/* the coloured block of the entry E under the header H at the store-queue address A; A moves on */
#define D8BLOCK(A, E, H) { \
    volatile Uint32 *x_ = SQ_PTR(A); \
    x_[0] = (H); x_[1] = cnk_bits((E)[1]); x_[2] = cnk_bits((E)[2]); x_[3] = cnk_bits((E)[3]); \
    x_[6] = ((Uint32 *)(E))[4]; \
    SQ_SEND(x_); \
    (A) += 32; \
}

/* the environment-mapped coloured block of the entry E under the header H, the uv U, V; A moves on */
#define EBLOCK(A, E, H, U, V) { \
    volatile Uint32 *x_ = SQ_PTR(A); \
    volatile Float *xf_ = (volatile Float *)x_; \
    x_[0] = (H); \
    x_[1] = ((Uint32 *)(E))[1]; \
    x_[2] = ((Uint32 *)(E))[2]; \
    x_[3] = ((Uint32 *)(E))[3]; \
    xf_[4] = CNK_FMAC(0.5f, (E)[6], (U)); \
    xf_[5] = CNK_FMAC(0.5f, (E)[7], (V)); \
    x_[6] = ((Uint32 *)(E))[4]; \
    x_[7] = ((Uint32 *)(E))[5]; \
    SQ_SEND(x_); \
    (A) += 32; \
}

/* 8C049754: njCnkSimplePolygon(ambient, strips, vbuf, flags, out): the strips (flags & 0x3FFF of them) of a polygon strip
   chunk, the facing triangles only, at the store queue out; returns the next block */
Uint32 *njCnkSimplePolygon(Float ambient, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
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
        v0 = vbuf + (*p++) * 8;
        sign = 1.0f;
        if (fl & 0x80000000)
            sign = -1.0f;
        if (n < 0) {
            n = -n;
            sign = -sign;
        }
        v1 = vbuf + (*p++) * 8;
        calc += n;
        n -= 2;
        run = 0;
        do {
            v2 = vbuf + (*p++) * 8;
            cross = ((v1[1] - v0[1]) * (v2[2] - v1[2]) - (v1[2] - v0[2]) * (v2[1] - v1[1])) * sign;
            if (0.0f > cross) {
                if (run == 0) {
                    SPBLOCK(o, v0, 0xE0000000, ambient);
                    run++;
                }
                SPBLOCK(o, v1, 0xE0000000, ambient);
                run++;
            } else if (run != 0) {
                run++;
                SPBLOCK(o, v1, 0xF0000000, ambient);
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
            SPBLOCK(o, v2, 0xF0000000, ambient);
            draw += run + 1;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}

/* 8C049904: njCnkSimplePolygonClip(ambient, strips, vbuf, flags, out): returns the next block. A triangle with a vertex
   whose zn is not over 1.0 ends the strip being written, and if some vertex has zn over 1.0 it is cut */
Uint32 *njCnkSimplePolygonClip(Float ambient, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 draw = 0, calc = 0;
    Sint32 n, run, cut;
    Float *v0, *v1, *v2;
    Float sign, cross;
    Uint32 fl = nj_flags;

    do {
        n = *p++;
        v0 = vbuf + (*p++) * 8;
        sign = 1.0f;
        if (fl & 0x80000000)
            sign = -1.0f;
        if (n < 0) {
            n = -n;
            sign = -sign;
        }
        v1 = vbuf + (*p++) * 8;
        calc += n;
        n -= 2;
        run = 0;
        do {
            v2 = vbuf + (*p++) * 8;
            cut = 1;
            if (!(1.0f > v0[0]) && !(1.0f > v1[0]) && !(1.0f > v2[0])) {
                cut = 0;
                cross = ((v1[1] - v0[1]) * (v2[2] - v1[2]) - (v1[2] - v0[2]) * (v2[1] - v1[1])) * sign;
                if (0.0f > cross) {
                    if (run == 0) {
                        SPBLOCK(o, v0, 0xE0000000, ambient);
                        run++;
                    }
                    SPBLOCK(o, v1, 0xE0000000, ambient);
                    run++;
                    goto next;
                }
            }
            if (run != 0) {
                run++;
                SPBLOCK(o, v1, 0xF0000000, ambient);
                draw += run;
                run = 0;
            }
            if (cut && (v0[0] > 1.0f || v1[0] > 1.0f || v2[0] > 1.0f))
                o = (Uint32)njCnkSimplePolygonNearClip(ambient, sign, v0, v1, v2, (Uint32 *)o);
        next:
            sign = -sign;
            n--;
            v0 = v1;
            p += skip;
            v1 = v2;
        } while (n != 0);
        if (run != 0) {
            SPBLOCK(o, v2, 0xF0000000, ambient);
            draw += run + 1;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}

/* 8C049B18: njCnkSimplePolygonD8(strips, vbuf, flags, out): the facing triangles of a coloured polygon strip chunk; returns
   the next block */
Uint32 *njCnkSimplePolygonD8(Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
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
        v0 = vbuf + (*p++) * 8;
        sign = 1.0f;
        if (fl & 0x80000000)
            sign = -1.0f;
        if (n < 0) {
            n = -n;
            sign = -sign;
        }
        v1 = vbuf + (*p++) * 8;
        calc += n;
        n -= 2;
        run = 0;
        do {
            v2 = vbuf + (*p++) * 8;
            cross = ((v1[1] - v0[1]) * (v2[2] - v1[2]) - (v1[2] - v0[2]) * (v2[1] - v1[1])) * sign;
            if (0.0f > cross) {
                if (run == 0) {
                    D8BLOCK(o, v0, 0xE0000000);
                    run++;
                }
                D8BLOCK(o, v1, 0xE0000000);
                run++;
            } else if (run != 0) {
                run++;
                D8BLOCK(o, v1, 0xF0000000);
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
            D8BLOCK(o, v2, 0xF0000000);
            draw += run + 1;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}

/* 8C049ED4: njCnkSimplePolygonD8Db(strips, vbuf, flags, out): the double-sided strips: every vertex is written, the strip's
   last under the end header (the strips have 3 vertices or more); the frame's counts grow by the strips' vertices */
Uint32 *njCnkSimplePolygonD8Db(Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 total = 0;
    Sint32 n, k;
    Float *e;

    do {
        n = *p++;
        if (n < 0)
            n = -n;
        total += n;
        for (k = 0; k < n; k++) {
            e = vbuf + (*p++) * 8;
            if (k >= 2)
                p += skip;
            D8BLOCK(o, e, k == n - 1 ? 0xF0000000 : 0xE0000000);
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += total;
    _nj_calc_polygon_ += total;
    return (Uint32 *)o;
}

/* 8C049FD0: njCnkSimplePolygonD8DbClip(strips, vbuf, flags, out): the double-sided coloured strips with the near clip. No
   culling: a triangle with every vertex's zn over 1.0 is written as the strip goes; one with a vertex not over 1.0 ends the
   strip being written (its second vertex, end header) and, if some vertex is over 1.0, is cut by the near clip */
Uint32 *njCnkSimplePolygonD8DbClip(Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 draw = 0, calc = 0;
    Sint32 n, run;
    Float *v0, *v1, *v2;
    Sint32 cut;

    do {
        n = *p++;
        v0 = vbuf + (*p++) * 8;
        if (n < 0)
            n = -n;
        v1 = vbuf + (*p++) * 8;
        calc += n;
        n -= 2;
        run = 0;
        do {
            v2 = vbuf + (*p++) * 8;
            cut = !(v0[0] > 1.0f) || !(v1[0] > 1.0f) || !(v2[0] > 1.0f);
            if (cut) {
                if (run != 0) {
                    run++;
                    D8BLOCK(o, v1, 0xF0000000);
                    draw += run;
                    run = 0;
                }
            } else {
                if (run == 0) {
                    D8BLOCK(o, v0, 0xE0000000);
                    run++;
                }
                D8BLOCK(o, v1, 0xE0000000);
                run++;
            }
            if (cut && (v0[0] > 1.0f || v1[0] > 1.0f || v2[0] > 1.0f))
                o = (Uint32)njCnkSimplePolygonD8DbNearClip(v0, v1, v2, (Uint32 *)o);
            p += skip;
            v0 = v1;
            v1 = v2;
        } while (--n != 0);
        if (run != 0) {
            D8BLOCK(o, v2, 0xF0000000);
            draw += run + 1;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}

/* 8C04AA80: njCnkSimplePolygonD8EnvDb(strips, vbuf, flags, out): every triangle, colour word as it is; the uv of each
   vertex is 0.5 * its normal (words 6, 7) plus the offset: the uv scroll plus 0.5 when nj_flags bit 17 is set, else 0.5 */
Uint32 *njCnkSimplePolygonD8EnvDb(Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 total = 0;
    Sint32 n, k;
    Float *e;
    Float u = 0.5f, v = 0.5f;

    if (nj_flags & 0x20000) {
        u = _nj_uv_scroll_u_ + 0.5f;
        v = _nj_uv_scroll_v_ + 0.5f;
    }
    do {
        n = *p++;
        if (n < 0)
            n = -n;
        total += n;
        for (k = 0; k < n; k++) {
            e = vbuf + (*p++) * 8;
            if (k >= 2)
                p += skip;
            EBLOCK(o, e, k == n - 1 ? 0xF0000000 : 0xE0000000, u, v);
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += total;
    _nj_calc_polygon_ += total;
    return (Uint32 *)o;
}
