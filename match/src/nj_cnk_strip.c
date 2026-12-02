/* nj_cnk_strip.c: the Easy chunk model's strips, not clipped: the strip chunk's strips of vertex indexes (and a u and a v
   each for the textured ones) become PVR vertex blocks (32 bytes each, written to the store queue and sent). A strip is
   its vertex count (negative for the other winding: its absolute value is used) and its vertices: the first two have the
   index (and u, v) only, each of the others a number of user words after them (the chunk's flags, bits 14-15, in shorts).
   A vertex's index is the screen-vertex buffer's entry (16 bytes: x, y, 1/zn and the fourth word nj_cnk_vlist's routines
   made); the block is: word 0 the header 0xE0000000 (0xF0000000 for the strip's last vertex), 1 to 3 x, y, 1/zn, then
   either the polygon's colour word (6) and 0xF0000000 (7) with words 4 and 5 left, or u and v (4, 5), the fourth word (6)
   and the fourth word less 1.0 (7). Returns the next block. The frame's polygon counts (drawn and calculated) grow by
   the vertices. */
#include "sdk.h"
#ifndef __MWERKS__
#include <string.h>
#endif
#include "nj_cnk.h"

#ifndef __MWERKS__
/* The port's (nj_cnk.h, ika_draw_cull): the strips with only the triangles that face the viewer written, the way
   njCnkSimpleTexture walks them (its comment and njCnkSimplePolygon's say how): a strip is walked as triangles, the
   winding's sign turning at each (and with the count's sign, and the mirror flag); a facing one's corners go out as a
   strip that ends where the next does not face (or is wholly off the screen). tex: with a u and a v each (scale), the textured block. */
int cnk_easy_both;
unsigned cnk_easy_count[4], cnk_easy_tris[2];      /* the textured chunks by their head's bits; triangles walked, written */

#define EZBLOCK(A, E, H, U, V) { \
    volatile Uint32 *x_ = (volatile Uint32 *)SQ_PTR(A); \
    if (tex) { \
        x_[7] = cnk_bits(cnk_float(((Uint32 *)(E))[3]) - 1.0f); x_[6] = ((Uint32 *)(E))[3]; \
        x_[5] = cnk_bits(V); x_[4] = cnk_bits(U); \
    } else { \
        x_[7] = 0xF0000000; x_[6] = ((Uint32 *)(E))[3]; \
    } \
    x_[3] = ((Uint32 *)(E))[2]; x_[2] = ((Uint32 *)(E))[1]; x_[1] = ((Uint32 *)(E))[0]; \
    x_[0] = (H); \
    SQ_SEND(x_); \
    (A) += 32; \
}

/* every corner past the same side of the screen (640 by 480, a pixel's margin): the triangle is not drawn, so it is
   not written either (17% of a heavy frame's triangles). On the floats' bits, as integers: x < -1 is the sign with
   more than 1.0's bits, x > 641 no sign and more than 641.0's (the A9 stalls on a float comparison, and this and the
   facing test are asked of every corner walked: 2 ms of a heavy frame of stage 2) */
static int ez_off(const Float *a, const Float *b, const Float *c)
{
    Uint32 ax, bx, cx, ay, by, cy;
    memcpy(&ax, a, 4), memcpy(&ay, a + 1, 4);
    memcpy(&bx, b, 4), memcpy(&by, b + 1, 4);
    memcpy(&cx, c, 4), memcpy(&cy, c + 1, 4);
    return ((ax > 0xBF800000u) & (bx > 0xBF800000u) & (cx > 0xBF800000u)) |
           (((Sint32)ax > 0x44204000) & ((Sint32)bx > 0x44204000) & ((Sint32)cx > 0x44204000)) |
           ((ay > 0xBF800000u) & (by > 0xBF800000u) & (cy > 0xBF800000u)) |
           (((Sint32)ay > 0x43F08000) & ((Sint32)by > 0x43F08000) & ((Sint32)cy > 0x43F08000));
}

/* a corner out. direct (the port's ika_easy_direct, host/ta.c's ika_ta_easy_corner): handed to the TA's decoder as it
   is; else its 32-byte block written and sent. Its u and v are made here, for the corners that are written only (four
   in five of stage 2's are not) */
extern int ika_easy_direct __attribute__((weak));
extern int ika_ta_easy_ok(int tex) __attribute__((weak));
extern void ika_ta_easy_corner(const Uint32 *e, Float u, Float v, int tex, int end) __attribute__((weak));
/* the back end's least doubled area of a triangle it draws (render/rd_gl1.c; none: 0), and the decoder told that the
   strips' triangles are tested here, so that it does not test them again (host/ta.c) */
extern Uint32 rd_gl1_cull_bits __attribute__((weak));
extern void ika_ta_strip_tested(int on) __attribute__((weak));
#define EZPUT(E, UV, END) { \
    Float u_ = 0.0f, w_ = 0.0f; \
    if (tex) { u_ = (Float)(UV)[0] * scale; w_ = (Float)(UV)[1] * scale; } \
    if (direct) { ika_ta_easy_corner((const Uint32 *)(E), u_, w_, tex, (END)); o += 32; } \
    else EZBLOCK(o, E, (END) ? 0xF0000000 : 0xE0000000, u_, w_) \
}

static Uint32 *easy_strips_facing(Float scale, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out, int tex)
{
    int both = cnk_keep_faces();            /* every facing written (two-sided, or seen through) */
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 draw = 0, calc = 0;
    Sint32 n, run, k;
    Float *v0, *v1, *v2;
    Sint16 *t0 = p, *t1 = p, *t2 = p;       /* each corner's u and v, where the strip has them */
    Float cross;
    Uint32 sign, cb;                        /* the winding's sign as the float's sign bit, and the cross product's bits */
    Uint32 fl = nj_flags;
    int direct = &ika_easy_direct != 0 && ika_easy_direct && &ika_ta_easy_ok != 0 && (o & 0xFC000000u) != 0xE0000000u &&
                 ika_ta_easy_ok(tex);
    Uint32 small = !both && direct && &rd_gl1_cull_bits != 0 ? rd_gl1_cull_bits : 0;

    if (direct && &ika_ta_strip_tested != 0)
        ika_ta_strip_tested(small != 0);
    do {
        n = *p++;
        sign = fl & 0x80000000;
        if (n < 0) {
            n = -n;
            sign ^= 0x80000000;
        }
        calc += n;
        if (n < 3) {                        /* no triangle: its vertices passed over */
            for (k = 0; k < n; k++)
                p += tex ? 3 : 1;
            nstrips--;
            continue;
        }
        v0 = vbuf + (*p++) * 4;
        if (tex) {
            t0 = p;
            p += 2;
        }
        v1 = vbuf + (*p++) * 4;
        if (tex) {
            t1 = p;
            p += 2;
        }
        n -= 2;
        run = 0;
        v2 = v1;
        do {
            v2 = vbuf + (*p++) * 4;
            if (tex) {
                t2 = p;
                p += 2;
            }
            /* 0 > cross times the winding's sign: negative, not zero and not a NaN, on its bits */
            cross = (v2[0] - v1[0]) * (v0[1] - v1[1]) - (v2[1] - v1[1]) * (v0[0] - v1[0]);
            memcpy(&cb, &cross, 4);
            cb ^= sign;
            sign ^= 0x80000000;
            if ((both || (cb - 0x80000001u <= 0xFF800000u - 0x80000001u && (cb & 0x7FFFFFFFu) >= small)) &&
                !ez_off(v0, v1, v2)) {
                if (run == 0) {
                    EZPUT(v0, t0, 0);
                    run++;
                }
                EZPUT(v1, t1, 0);
                run++;
            } else if (run != 0) {
                run++;
                EZPUT(v1, t1, 1);
                draw += run;
                run = 0;
            }
            p += skip;
            v0 = v1;
            v1 = v2;
            n--;
            t0 = t1;
            t1 = t2;
        } while (n != 0);
        if (run != 0) {
            EZPUT(v2, t2, 1);
            draw += run + 1;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    cnk_easy_tris[0] += (unsigned)calc, cnk_easy_tris[1] += (unsigned)draw;
    return (Uint32 *)o;
}
#endif

/* 8C03F650: njCnkEasyPolygon(strips, vbuf, flags, out): the strips (flags & 0x3FFF of them) of a polygon strip chunk
   (no texture): blocks of the vertices' x, y, 1/zn and fourth word, from the buffer vbuf, at the store queue out. */
Uint32 *njCnkEasyPolygon(Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 a = (Uint32)out;
    Sint32 total = 0;
    Sint32 n, k;
    Uint32 *e;
    volatile Uint32 *x;

#ifndef __MWERKS__
    if (cnk_cull())
        return easy_strips_facing(0.0f, p, vbuf, flags, out, 0);
#endif
    do {
        n = *p++;
        if (n < 0)
            n = -n;
        total += n;
        for (k = 0; k < n; k++) {
            e = (Uint32 *)(vbuf + (*p++) * 4);
            if (k >= 2)
                p += skip;
            x = (volatile Uint32 *)SQ_PTR(a);
            x[7] = 0xF0000000;
            x[6] = e[3];
            x[3] = e[2];
            x[2] = e[1];
            x[1] = e[0];
            x[0] = (k == n - 1) ? 0xF0000000 : 0xE0000000;
            SQ_SEND(x);
            a += 32;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += total;
    _nj_calc_polygon_ += total;
    return (Uint32 *)a;
}

/* 8C03FE5C: njCnkEasyTexture(scale, strips, vbuf, flags, out): as njCnkEasyPolygon, for a textured strip chunk: each
   vertex has a u and a v (16-bit, times scale: 1/256 or 1/1024) after its index; the block holds them and the intensity
   (the fourth word as it is) with the intensity less 1.0 */
Uint32 *njCnkEasyTexture(Float scale, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 a = (Uint32)out;
    Sint32 total = 0;
    Sint32 n, k;
    Uint32 *e;
    Float u, v;
    volatile Uint32 *x;

#ifndef __MWERKS__
    cnk_easy_count[cnk_easy_both >> 3 & 3]++;       /* (a count for the port's log: plain, use alpha, two-sided, both) */
    if (cnk_cull())
        return easy_strips_facing(scale, p, vbuf, flags, out, 1);
#endif
    do {
        n = *p++;
        if (n < 0)
            n = -n;
        total += n;
        for (k = 0; k < n; k++) {
            e = (Uint32 *)(vbuf + (*p++) * 4);
            u = (Float)(*p++) * scale;
            v = (Float)(*p++) * scale;
            if (k >= 2)
                p += skip;
            x = (volatile Uint32 *)SQ_PTR(a);
            x[7] = cnk_bits(cnk_float(e[3]) - 1.0f);
            x[6] = e[3];
            x[5] = cnk_bits(v);
            x[4] = cnk_bits(u);
            x[3] = e[2];
            x[2] = e[1];
            x[1] = e[0];
            x[0] = (k == n - 1) ? 0xF0000000 : 0xE0000000;
            SQ_SEND(x);
            a += 32;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += total;
    _nj_calc_polygon_ += total;
    return (Uint32 *)a;
}
