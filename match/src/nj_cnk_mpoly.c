/* nj_cnk_mpoly.c: the multi-light Easy chunk model's plain strips (njCnkEasyMultiPolygon, its Clip and NearClip). The
   screen-vertex buffer's entries are 8 words (nj_cnk_mvertex.c): zn, x, y, 1 / zn, alpha, r, g, b. A strip (a count, its
   sign not mattering, then an index a vertex, user words after the third) goes to the store queue a block a vertex: header
   (0xE0000000, the last 0xF0000000), x, y, 1 / zn, and the colour made by the material: alpha times m0, then each of r, g, b
   times m1, m2, m3 and plus o0, o1, o2 (the floats the callers pass in fr4 to fr10). The Clip routine, for a vertex in
   front of the near clip (zn not below 1.0), writes those strips as they are and for the triangles with a vertex behind
   cuts the triangle (NearClip, as nj_cnk_nearclip.c does for the single light, with the colour from the interpolated
   entry words by the game's fmac). A strip has 3 vertices or more. */
#include "sdk.h"
#include "nj_cnk_multi.h"

extern Uint32 _nj_flat_model_flag_;
Uint32 *njCnkEasyMultiPolygonNearClip(Float m0, Float m1, Float m2, Float m3, Float o0, Float o1, Float o2, Float *a, Float *b,
                                      Float *c, Uint32 *out);

#define IN_FRONT(Z) (!(1.0f > (Z)))

/* the entry E of the buffer as a block at address A under header H; A moves on */
#define MP_BLOCK(A, E, H) { \
    volatile Uint32 *x_ = (volatile Uint32 *)SQ_PTR(A); \
    x_[0] = (H); x_[1] = ((Uint32 *)(E))[1]; x_[2] = ((Uint32 *)(E))[2]; x_[3] = ((Uint32 *)(E))[3]; \
    x_[4] = cnk_bits(cnk_float(((Uint32 *)(E))[4]) * m0); \
    x_[5] = cnk_bits(cnk_float(((Uint32 *)(E))[5]) * m1 + o0); \
    x_[6] = cnk_bits(cnk_float(((Uint32 *)(E))[6]) * m2 + o1); \
    x_[7] = cnk_bits(cnk_float(((Uint32 *)(E))[7]) * m3 + o2); \
    SQ_SEND(x_); \
    (A) += 32; \
}

/* 8C03DAEC: njCnkEasyMultiPolygon(m0, m1, m2, m3, o0, o1, o2, strips, vbuf, flags, out): the strips as they are. Returns the
   next block. */
Uint32 *njCnkEasyMultiPolygon(Float m0, Float m1, Float m2, Float m3, Float o0, Float o1, Float o2, Sint16 *p, Float *vbuf,
                              Sint32 flags, Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 draw = 0, calc = 0;
    Sint32 n, k;
    Float *v;

    do {
        n = *p++;
        if (n < 0)
            n = -n;
        calc += n;
        draw += n;
        v = vbuf + (*p++) * 8;
        MP_BLOCK(o, v, 0xE0000000);
        v = vbuf + (*p++) * 8;
        for (k = 1; k < n - 1; k++) {
            MP_BLOCK(o, v, 0xE0000000);
            v = vbuf + (*p++) * 8;
            p += skip;
        }
        MP_BLOCK(o, v, 0xF0000000);
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}

/* 8C03DC08: njCnkEasyMultiPolygonClip(m0, m1, m2, m3, o0, o1, o2, strips, vbuf, flags, out): the strips as triangles (vertex
   k - 2, k - 1, k): one with all three in front (zn not below 1.0) goes on the strip as it is (its first vertex when the
   strip is not begun, then each next one); one that is not ends the strip (the last vertex with the end header) and, if
   some vertex is in front, is cut by NearClip. Returns the next block. */
Uint32 *njCnkEasyMultiPolygonClip(Float m0, Float m1, Float m2, Float m3, Float o0, Float o1, Float o2, Sint16 *p, Float *vbuf,
                                  Sint32 flags, Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 draw = 0, calc = 0;
    Sint32 n, k, began;
    Float *prev, *cur, *next;

    do {
        n = *p++;
        if (n < 0)
            n = -n;
        calc += n;
        k = n - 2;
        began = 0;
        prev = vbuf + (*p++) * 8;
        cur = vbuf + (*p++) * 8;
        next = vbuf + (*p++) * 8;
        for (;;) {
            if (IN_FRONT(prev[0]) && IN_FRONT(cur[0]) && IN_FRONT(next[0])) {
                if (began == 0) {
                    MP_BLOCK(o, prev, 0xE0000000);
                    began++;
                }
                MP_BLOCK(o, cur, 0xE0000000);
                began++;
            } else {
                if (began != 0) {
                    MP_BLOCK(o, cur, 0xF0000000);
                    draw += began + 1;
                    began = 0;
                }
                if (IN_FRONT(prev[0]) || IN_FRONT(cur[0]) || IN_FRONT(next[0]))
                    o = (Uint32)njCnkEasyMultiPolygonNearClip(m0, m1, m2, m3, o0, o1, o2, prev, cur, next, (Uint32 *)o);
            }
            k--;
            p += skip;
            prev = cur;
            cur = next;
            if (k == 0)
                break;
            next = vbuf + (*p++) * 8;
        }
        if (began != 0) {
            MP_BLOCK(o, next, 0xF0000000);
            draw += began + 1;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}

/* 8C03DE04: njCnkEasyMultiPolygonNearClip(m0, m1, m2, m3, o0, o1, o2, a, b, c, out): the triangle of entries a, b, c cut at the
   plane zn = 1.0 and written as 3 or 4 blocks (nj_cnk_nearclip.c's cut for the single light; here an edge that crosses
   gets the screen position from the scaled view position: (x - cx) * zn, and the colour the interpolated entry words made
   by the material by fmac: m * word + o, alpha times m0). A triangle all past one edge of the screen is dropped. Returns
   the next block. */
Uint32 *njCnkEasyMultiPolygonNearClip(Float m0, Float m1, Float m2, Float m3, Float o0, Float o1, Float o2, Float *a, Float *b,
                                      Float *c, Uint32 *out)
{
    Float *e[3];
    Float vx[3], vy[3];
    Uint32 slot[4][7];                  /* screen x, y, 1 / zn, then r, g, b, alpha */
    Float cx = _nj_screen_.cx, cy = _nj_screen_.cy;
    Float t, ox, oy, i4, i5, i6, i7;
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
            if (_nj_flat_model_flag_ == 0) {
                i5 = CNK_FMAC(t, ce[5] - pe[5], pe[5]);
                slot[n][3] = cnk_bits(CNK_FMAC(m1, i5, o0));
                i6 = CNK_FMAC(t, ce[6] - pe[6], pe[6]);
                slot[n][4] = cnk_bits(CNK_FMAC(m2, i6, o1));
                i7 = CNK_FMAC(t, ce[7] - pe[7], pe[7]);
                slot[n][5] = cnk_bits(CNK_FMAC(m3, i7, o2));
                i4 = CNK_FMAC(t, ce[4] - pe[4], pe[4]);
                slot[n][6] = cnk_bits(i4 * m0);
            }
            n++;
        }
        if (ce[0] > 1.0f) {
            slot[n][0] = cnk_bits(ce[1]);
            slot[n][1] = cnk_bits(ce[2]);
            slot[n][2] = cnk_bits(ce[3]);
            if (_nj_flat_model_flag_ == 0) {
                slot[n][3] = cnk_bits(CNK_FMAC(m1, ce[5], o0));
                slot[n][4] = cnk_bits(CNK_FMAC(m2, ce[6], o1));
                slot[n][5] = cnk_bits(CNK_FMAC(m3, ce[7], o2));
                slot[n][6] = cnk_bits(ce[4] * m0);
            }
            n++;
        }
        prev = i;
    }
    if (_nj_flat_model_flag_ != 0) {
        slot[2][3] = cnk_bits(CNK_FMAC(m1, c[5], o0));
        slot[2][4] = cnk_bits(CNK_FMAC(m2, c[6], o1));
        slot[2][5] = cnk_bits(CNK_FMAC(m3, c[7], o2));
        slot[2][6] = cnk_bits(c[4] * m0);
        if (n != 3) {
            slot[3][3] = cnk_bits(CNK_FMAC(m1, c[5], o0));
            slot[3][4] = cnk_bits(CNK_FMAC(m2, c[6], o1));
            slot[3][5] = cnk_bits(CNK_FMAC(m3, c[7], o2));
            slot[3][6] = cnk_bits(c[4] * m0);
        }
    }
#define NC_MBLOCK(S, H) { \
    volatile Uint32 *x_ = (volatile Uint32 *)SQ_PTR(o); \
    x_[0] = (H); x_[1] = (S)[0]; x_[2] = (S)[1]; x_[3] = (S)[2]; x_[4] = (S)[6]; x_[5] = (S)[3]; x_[6] = (S)[4]; \
    x_[7] = (S)[5]; \
    SQ_SEND(x_); \
    o += 32; \
}
    NC_MBLOCK(slot[0], 0xE0000000);
    NC_MBLOCK(slot[1], 0xE0000000);
    if (n != 3)
        NC_MBLOCK(slot[3], 0xE0000000);
    NC_MBLOCK(slot[2], 0xF0000000);
#undef NC_MBLOCK
    _nj_draw_polygon_ += n;
    return (Uint32 *)o;
}
