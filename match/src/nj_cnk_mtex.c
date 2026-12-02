/* nj_cnk_mtex.c: the multi-light Easy chunk model's textured strips (njCnkEasyMultiTexture, its Clip and NearClip), as
   nj_cnk_mpoly.c does for the plain ones. The screen-vertex buffer's entries are 8 words (zn, x, y, 1 / zn, alpha, r, g,
   b: nj_cnk_mvertex.c); after each vertex's index its u and v (16 bits, times the scale). A vertex goes to the store queue
   as two blocks: A, the header (0xE0000000, the last vertex's 0xF0000000), x, y, 1 / zn, u, v (words 6 and 7 are left); and
   B, the colours, from the material's alpha factor m0 and the colour terms r, g, b (m1 to m3 less 1.0, the game takes
   that off once): word 0 and 4 alpha times m0 (word 4 is left by the cut), 5 to 7 each colour plus its term, 1 to 3 the
   same plus 1.0. The Clip routine is as the plain one's, the near clip cutting a triangle with NearClip. */
#include "sdk.h"
#include "nj_cnk_multi.h"

extern Uint32 _nj_flat_model_flag_;
Uint32 *njCnkEasyMultiTextureNearClip(Float u0, Float v0, Float u1, Float v1, Float u2, Float v2, Float m0, Float r_add,
                                      Float g_add, Float b_add, Float *a, Float *b, Float *c, Uint32 *out);

#define IN_FRONT(Z) (!(1.0f > (Z)))

/* the entry E, with u and v U and V, as its two blocks at address O under header H; O moves on */
#define MT_VERTEX(O, E, U, V, H) { \
    volatile Uint32 *x_ = (volatile Uint32 *)SQ_PTR(O); \
    Float al_ = cnk_float(((Uint32 *)(E))[4]) * m0; \
    Float r_ = cnk_float(((Uint32 *)(E))[5]) + r1; \
    Float g_ = cnk_float(((Uint32 *)(E))[6]) + g1; \
    Float b_ = cnk_float(((Uint32 *)(E))[7]) + b1; \
    x_[0] = (H); x_[1] = ((Uint32 *)(E))[1]; x_[2] = ((Uint32 *)(E))[2]; x_[3] = ((Uint32 *)(E))[3]; \
    x_[4] = cnk_bits(U); x_[5] = cnk_bits(V); \
    SQ_SEND(x_); \
    x_ = (volatile Uint32 *)SQ_PTR((O) + 32); \
    x_[0] = cnk_bits(al_); x_[1] = cnk_bits(r_ + 1.0f); x_[2] = cnk_bits(g_ + 1.0f); x_[3] = cnk_bits(b_ + 1.0f); \
    x_[4] = cnk_bits(al_); x_[5] = cnk_bits(r_); x_[6] = cnk_bits(g_); x_[7] = cnk_bits(b_); \
    SQ_SEND(x_); \
    (O) += 64; \
}

#ifndef __MWERKS__
/* The port's (nj_cnk.h, ika_draw_cull; nj_cnk_strip.c's easy_strips_facing says how): the strips walked as triangles,
   the ones that face away (unless the chunk is two-sided or seen through) or lie wholly off the screen not written, the
   others' corners handed straight to the TA's decoder where it takes them (host/ta.c's ika_ta_multi_corner), each with
   its colours made as MT_VERTEX makes them. An entry's x and y are its words 1 and 2. */
#include <string.h>
extern int ika_easy_direct __attribute__((weak));
extern int ika_ta_multi_ok(void) __attribute__((weak));
extern void ika_ta_multi_corner(const Uint32 *e, Float u, Float v, Float al, Float r, Float g, Float b, int end)
    __attribute__((weak));
extern Uint32 rd_gl1_cull_bits __attribute__((weak));       /* (nj_cnk_strip.c says what the two are) */
extern void ika_ta_strip_tested(int on) __attribute__((weak));

static int mt_off(const Float *a, const Float *b, const Float *c)
{
    Uint32 ax, bx, cx, ay, by, cy;
    memcpy(&ax, a + 1, 4), memcpy(&ay, a + 2, 4);
    memcpy(&bx, b + 1, 4), memcpy(&by, b + 2, 4);
    memcpy(&cx, c + 1, 4), memcpy(&cy, c + 2, 4);
    return ((ax > 0xBF800000u) & (bx > 0xBF800000u) & (cx > 0xBF800000u)) |
           (((Sint32)ax > 0x44204000) & ((Sint32)bx > 0x44204000) & ((Sint32)cx > 0x44204000)) |
           ((ay > 0xBF800000u) & (by > 0xBF800000u) & (cy > 0xBF800000u)) |
           (((Sint32)ay > 0x43F08000) & ((Sint32)by > 0x43F08000) & ((Sint32)cy > 0x43F08000));
}

#define MTPUT(E, UV, END) { \
    Float u_ = (Float)(UV)[0] * scale, w_ = (Float)(UV)[1] * scale; \
    if (direct) { \
        ika_ta_multi_corner((const Uint32 *)(E), u_, w_, cnk_float(((Uint32 *)(E))[4]) * m0, \
                            cnk_float(((Uint32 *)(E))[5]) + r1, cnk_float(((Uint32 *)(E))[6]) + g1, \
                            cnk_float(((Uint32 *)(E))[7]) + b1, (END)); \
        o += 64; \
    } else MT_VERTEX(o, E, u_, w_, (END) ? 0xF0000000 : 0xE0000000) \
}

static Uint32 *multi_strips_facing(Float m0, Float m1, Float m2, Float m3, Float scale, Sint16 *p, Float *vbuf,
                                   Sint32 flags, Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 draw = 0, calc = 0;
    Sint32 n, run, k;
    Float r1 = m1 - 1.0f, g1 = m2 - 1.0f, b1 = m3 - 1.0f;
    Float *v0, *v1, *v2;
    Sint16 *t0, *t1, *t2;
    Float cross;
    Uint32 sign, cb;
    Uint32 fl = nj_flags;
    int both = cnk_keep_faces();
    int direct = &ika_easy_direct != 0 && ika_easy_direct && &ika_ta_multi_ok != 0 && (o & 0xFC000000u) != 0xE0000000u &&
                 ika_ta_multi_ok();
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
                p += 3;
            nstrips--;
            continue;
        }
        v0 = vbuf + (*p++) * 8;
        t0 = p;
        p += 2;
        v1 = vbuf + (*p++) * 8;
        t1 = p;
        p += 2;
        n -= 2;
        run = 0;
        v2 = v1, t2 = t1;
        do {
            v2 = vbuf + (*p++) * 8;
            t2 = p;
            p += 2;
            cross = (v2[1] - v1[1]) * (v0[2] - v1[2]) - (v2[2] - v1[2]) * (v0[1] - v1[1]);
            memcpy(&cb, &cross, 4);
            cb ^= sign;
            sign ^= 0x80000000;
            if ((both || (cb - 0x80000001u <= 0xFF800000u - 0x80000001u && (cb & 0x7FFFFFFFu) >= small)) &&
                !mt_off(v0, v1, v2)) {
                if (run == 0) {
                    MTPUT(v0, t0, 0);
                    run++;
                }
                MTPUT(v1, t1, 0);
                run++;
            } else if (run != 0) {
                run++;
                MTPUT(v1, t1, 1);
                draw += run;
                run = 0;
            }
            p += skip;
            v0 = v1;
            v1 = v2;
            t0 = t1;
            t1 = t2;
            n--;
        } while (n != 0);
        if (run != 0) {
            MTPUT(v2, t2, 1);
            draw += run + 1;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}
#endif

/* 8C03E334: njCnkEasyMultiTexture(m0, m1, m2, m3, scale, strips, vbuf, flags, out): the strips as they are. Returns the next
   block. */
Uint32 *njCnkEasyMultiTexture(Float m0, Float m1, Float m2, Float m3, Float scale, Sint16 *p, Float *vbuf, Sint32 flags,
                              Uint32 *out)
{
#ifndef __MWERKS__
    if (cnk_cull())
        return multi_strips_facing(m0, m1, m2, m3, scale, p, vbuf, flags, out);
#endif
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 draw = 0, calc = 0;
    Sint32 n, k;
    Float r1 = m1 - 1.0f, g1 = m2 - 1.0f, b1 = m3 - 1.0f;
    Float *v;
    Float u, w;

    do {
        n = *p++;
        if (n < 0)
            n = -n;
        calc += n;
        draw += n;
        v = vbuf + (*p++) * 8;
        u = (Float)(*p++) * scale;
        w = (Float)(*p++) * scale;
        for (k = 1; k < n; k++) {
            MT_VERTEX(o, v, u, w, 0xE0000000);
            v = vbuf + (*p++) * 8;
            u = (Float)(*p++) * scale;
            w = (Float)(*p++) * scale;
            if (k >= 2)
                p += skip;
        }
        MT_VERTEX(o, v, u, w, 0xF0000000);
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}

/* 8C03E4B4: njCnkEasyMultiTextureClip(m0, m1, m2, m3, scale, strips, vbuf, flags, out): as nj_cnk_mpoly.c's Clip for the
   textured strips. The cut gets the three vertices' u, v and the colour terms as the game rebuilds them (m + 1.0 - 1.0, in
   float) */
Uint32 *njCnkEasyMultiTextureClip(Float m0, Float m1, Float m2, Float m3, Float scale, Sint16 *p, Float *vbuf, Sint32 flags,
                                  Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 draw = 0, calc = 0;
    Sint32 n, k, began;
    Float r1 = m1 - 1.0f, g1 = m2 - 1.0f, b1 = m3 - 1.0f;
    Float *prev, *cur, *next;
    Float u0, v0, u1, v1, u2, v2;

    do {
        n = *p++;
        if (n < 0)
            n = -n;
        calc += n;
        k = n - 2;
        began = 0;
        prev = vbuf + (*p++) * 8;
        u0 = (Float)(*p++) * scale;
        v0 = (Float)(*p++) * scale;
        cur = vbuf + (*p++) * 8;
        u1 = (Float)(*p++) * scale;
        v1 = (Float)(*p++) * scale;
        for (;;) {
            next = vbuf + (*p++) * 8;
            u2 = (Float)(*p++) * scale;
            v2 = (Float)(*p++) * scale;
            if (IN_FRONT(prev[0]) && IN_FRONT(cur[0]) && IN_FRONT(next[0])) {
                if (began == 0) {
                    MT_VERTEX(o, prev, u0, v0, 0xE0000000);
                    began++;
                }
                MT_VERTEX(o, cur, u1, v1, 0xE0000000);
                began++;
            } else {
                if (began != 0) {
                    MT_VERTEX(o, cur, u1, v1, 0xF0000000);
                    draw += began + 1;
                    began = 0;
                }
                if (IN_FRONT(prev[0]) || IN_FRONT(cur[0]) || IN_FRONT(next[0]))
                    o = (Uint32)njCnkEasyMultiTextureNearClip(u0, v0, u1, v1, u2, v2, m0, r1 + 1.0f, g1 + 1.0f, b1 + 1.0f,
                                                              prev, cur, next, (Uint32 *)o);
            }
            p += skip;
            prev = cur;
            cur = next;
            u0 = u1;
            v0 = v1;
            u1 = u2;
            v1 = v2;
            k--;
            if (k == 0)
                break;
        }
        if (began != 0) {
            MT_VERTEX(o, next, u2, v2, 0xF0000000);
            draw += began + 1;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}

/* 8C03E734: njCnkEasyMultiTextureNearClip(u0, v0, u1, v1, u2, v2, m0, r_add, g_add, b_add, a, b, c, out): the triangle of
   entries a, b, c with the vertices' u and v, cut at the plane zn = 1.0 and written as 3 or 4 vertices (two blocks each:
   as nj_cnk_mpoly.c's cut, with the interpolated u and v, and each colour the interpolated word (fmac) plus its term, the
   alpha times m0). Returns the next block. */
Uint32 *njCnkEasyMultiTextureNearClip(Float u0, Float v0, Float u1, Float v1, Float u2, Float v2, Float m0, Float r_add,
                                      Float g_add, Float b_add, Float *a, Float *b, Float *c, Uint32 *out)
{
    Float *e[3];
    Float vx[3], vy[3], uu[3], vv[3];
    Uint32 slot[4][9];                  /* screen x, y, 1 / zn, u, v, then r, g, b, alpha */
    Float cx = _nj_screen_.cx, cy = _nj_screen_.cy;
    Float t, ox, oy;
    Float *pe, *ce;
    Sint32 i, prev, n, oa, ob, oc;
    Uint32 o = (Uint32)out;

    if (nj_flags & 0x10000)
        return out;
    OUTCODE(oa, a + 1);
    OUTCODE(ob, b + 1);
    OUTCODE(oc, c + 1);
    if (oa & ob & oc)
        return out;
    e[0] = a;
    e[1] = b;
    e[2] = c;
    uu[0] = u0;
    vv[0] = v0;
    uu[1] = u1;
    vv[1] = v1;
    uu[2] = u2;
    vv[2] = v2;
    for (i = 0; i < 3; i++) {
        vx[i] = (e[i][1] - cx) * e[i][0];
        vy[i] = (e[i][2] - cy) * e[i][0];
    }
    n = 0;
    prev = 2;
    for (i = 0; i < 3; i++) {
        pe = e[prev];
        ce = e[i];
        if ((!(pe[0] > 1.0f)) != (!(ce[0] > 1.0f))) {
            t = (1.0f + -pe[0]) / (ce[0] - pe[0]);
            ox = CNK_FMAC(t, vx[i] - vx[prev], vx[prev]);
            oy = CNK_FMAC(t, vy[i] - vy[prev], vy[prev]);
            slot[n][0] = cnk_bits(cx + ox);
            slot[n][1] = cnk_bits(cy + oy);
            slot[n][2] = cnk_bits(1.0f);
            slot[n][3] = cnk_bits(CNK_FMAC(t, uu[i] - uu[prev], uu[prev]));
            slot[n][4] = cnk_bits(CNK_FMAC(t, vv[i] - vv[prev], vv[prev]));
            if (_nj_flat_model_flag_ == 0) {
                slot[n][5] = cnk_bits(CNK_FMAC(t, ce[5] - pe[5], pe[5]) + r_add);
                slot[n][6] = cnk_bits(CNK_FMAC(t, ce[6] - pe[6], pe[6]) + g_add);
                slot[n][7] = cnk_bits(CNK_FMAC(t, ce[7] - pe[7], pe[7]) + b_add);
                slot[n][8] = cnk_bits(CNK_FMAC(t, ce[4] - pe[4], pe[4]) * m0);
            }
            n++;
        }
        if (ce[0] > 1.0f) {
            slot[n][0] = cnk_bits(ce[1]);
            slot[n][1] = cnk_bits(ce[2]);
            slot[n][2] = cnk_bits(ce[3]);
            slot[n][3] = cnk_bits(uu[i]);
            slot[n][4] = cnk_bits(vv[i]);
            if (_nj_flat_model_flag_ == 0) {
                slot[n][5] = cnk_bits(ce[5] + r_add);
                slot[n][6] = cnk_bits(ce[6] + g_add);
                slot[n][7] = cnk_bits(ce[7] + b_add);
                slot[n][8] = cnk_bits(ce[4] * m0);
            }
            n++;
        }
        prev = i;
    }
    if (_nj_flat_model_flag_ != 0) {
        slot[2][5] = cnk_bits(c[5] + r_add);
        slot[2][6] = cnk_bits(c[6] + g_add);
        slot[2][7] = cnk_bits(c[7] + b_add);
        slot[2][8] = cnk_bits(c[4] * m0);
        if (n != 3) {
            slot[3][5] = cnk_bits(c[5] + r_add);
            slot[3][6] = cnk_bits(c[6] + g_add);
            slot[3][7] = cnk_bits(c[7] + b_add);
            slot[3][8] = cnk_bits(c[4] * m0);
        }
    }
#define NC_TVERTEX(S, H) { \
    volatile Uint32 *x_ = (volatile Uint32 *)SQ_PTR(o); \
    x_[0] = (H); x_[1] = (S)[0]; x_[2] = (S)[1]; x_[3] = (S)[2]; x_[4] = (S)[3]; x_[5] = (S)[4]; \
    SQ_SEND(x_); \
    x_ = (volatile Uint32 *)SQ_PTR(o + 32); \
    x_[0] = (S)[8]; x_[1] = (S)[5]; x_[2] = (S)[6]; x_[3] = (S)[7]; \
    x_[5] = cnk_bits(cnk_float((S)[5]) + -1.0f); x_[6] = cnk_bits(cnk_float((S)[6]) + -1.0f); \
    x_[7] = cnk_bits(cnk_float((S)[7]) + -1.0f); \
    SQ_SEND(x_); \
    o += 64; \
}
    NC_TVERTEX(slot[0], 0xE0000000);
    NC_TVERTEX(slot[1], 0xE0000000);
    if (n != 3)
        NC_TVERTEX(slot[3], 0xE0000000);
    NC_TVERTEX(slot[2], 0xF0000000);
#undef NC_TVERTEX
    _nj_draw_polygon_ += n;
    return (Uint32 *)o;
}
