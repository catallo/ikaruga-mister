/* nj_cnk_easyclip.c: the Easy chunk model's strips when some vertex may be behind the near clip (the vertex routines
   counted vertices with 1/zn over 1.0): the strips are walked as triangles (vertex k - 2, k - 1, k) on the entries of the
   screen-vertex buffer (x, y, 1/zn, the fourth word). A vertex is in front when 0 < 1/zn <= 1. A triangle all in front is
   written as it is (the strip's first vertex when it is not begun, then each next one); one that is not ends the strip (the
   last vertex with the end header 0xF0000000) and, if some vertex is strictly in front (1/zn < 1), it is cut by the
   NearClip routine. The counts: the strip vertices (calc) and the blocks written (draw, by strip).
   The blocks' words: 0 header, 1 x, 2 y, 3 1/zn, and for the polygon 6 the fourth word (4, 5 and 7 are left), for the textured
   4 and 5 u and v, 6 the fourth word and 7 the fourth word less 1.0. */
#include "sdk.h"
#include "nj_cnk.h"

Uint32 *njCnkEasyPolygonNearClip(Float *a, Float *b, Float *c, Uint32 *out);
Uint32 *njCnkEasyTextureNearClip(Float u0, Float v0, Float u1, Float v1, Float u2, Float v2, Float *a, Float *b, Float *c,
                                 Uint32 *out);

#define IN_FRONT(Z) ((Z) > 0.0f && !((Z) > 1.0f))
#define STRICT_FRONT(Z) ((Z) > 0.0f && 1.0f > (Z))

/* the vertex entry e (4 words) as a polygon block under header H at address A; A moves on */
#define PBLOCK(A, E, H) { \
    volatile Uint32 *x_ = (volatile Uint32 *)SQ_PTR(A); \
    x_[6] = ((Uint32 *)(E))[3]; x_[3] = ((Uint32 *)(E))[2]; x_[2] = ((Uint32 *)(E))[1]; x_[1] = ((Uint32 *)(E))[0]; \
    x_[0] = (H); \
    SQ_SEND(x_); \
    (A) += 32; \
}

/* the same textured, with u and v */
#define TBLOCK(A, E, U, V, H) { \
    volatile Uint32 *x_ = (volatile Uint32 *)SQ_PTR(A); \
    x_[7] = cnk_bits(cnk_float(((Uint32 *)(E))[3]) - 1.0f); x_[6] = ((Uint32 *)(E))[3]; \
    x_[5] = cnk_bits(V); x_[4] = cnk_bits(U); \
    x_[3] = ((Uint32 *)(E))[2]; x_[2] = ((Uint32 *)(E))[1]; x_[1] = ((Uint32 *)(E))[0]; \
    x_[0] = (H); \
    SQ_SEND(x_); \
    (A) += 32; \
}

/* 8C03F728: njCnkEasyPolygonClip(strips, vbuf, flags, out): as njCnkEasyPolygon, with the near clip (above) */
Uint32 *njCnkEasyPolygonClip(Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 draw = 0, calc = 0;
    Sint32 n, k, began;
    Float *prev, *cur, *next;
    Float zp, zc, zn;

    do {
        n = *p++;
        if (n < 0)
            n = -n;
        calc += n;
        began = 0;
        prev = vbuf + (*p++) * 4;
        cur = vbuf + (*p++) * 4;
        zp = prev[2];
        zc = cur[2];
        k = n - 2;
        do {
            next = vbuf + (*p++) * 4;
            zn = next[2];
            if (IN_FRONT(zp) && IN_FRONT(zc) && IN_FRONT(zn)) {
                if (began == 0) {
                    PBLOCK(o, prev, 0xE0000000);
                    began++;
                }
                PBLOCK(o, cur, 0xE0000000);
                began++;
            } else {
                if (began != 0) {
                    PBLOCK(o, cur, 0xF0000000);
                    draw += began + 1;
                    began = 0;
                }
                if (STRICT_FRONT(zp) || STRICT_FRONT(zc) || STRICT_FRONT(zn))
                    o = (Uint32)njCnkEasyPolygonNearClip(prev, cur, next, (Uint32 *)o);
            }
            zp = zc;
            p += skip;
            zc = zn;
            prev = cur;
            cur = next;
            k--;
        } while (k != 0);
        if (began != 0) {
            PBLOCK(o, next, 0xF0000000);
            draw += began + 1;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}

/* 8C040A5C: njCnkEasyTextureClip(scale, strips, vbuf, flags, out): as njCnkEasyTexture, with the near clip (above); the cut
   gets the three vertices' u and v (the 16-bit words times scale) too */
Uint32 *njCnkEasyTextureClip(Float scale, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 draw = 0, calc = 0;
    Sint32 n, k, began;
    Float *prev, *cur, *next;
    Float zp, zc, zn;
    Float u0, v0, u1, v1, u2, v2;

    do {
        n = *p++;
        if (n < 0)
            n = -n;
        calc += n;
        began = 0;
        prev = vbuf + (*p++) * 4;
        u0 = (Float)(*p++) * scale;
        v0 = (Float)(*p++) * scale;
        cur = vbuf + (*p++) * 4;
        u1 = (Float)(*p++) * scale;
        v1 = (Float)(*p++) * scale;
        zp = prev[2];
        zc = cur[2];
        k = n - 2;
        do {
            next = vbuf + (*p++) * 4;
            u2 = (Float)(*p++) * scale;
            v2 = (Float)(*p++) * scale;
            zn = next[2];
            if (IN_FRONT(zp) && IN_FRONT(zc) && IN_FRONT(zn)) {
                if (began == 0) {
                    TBLOCK(o, prev, u0, v0, 0xE0000000);
                    began++;
                }
                TBLOCK(o, cur, u1, v1, 0xE0000000);
                began++;
            } else {
                if (began != 0) {
                    TBLOCK(o, cur, u1, v1, 0xF0000000);
                    draw += began + 1;
                    began = 0;
                }
                if (STRICT_FRONT(zp) || STRICT_FRONT(zc) || STRICT_FRONT(zn))
                    o = (Uint32)njCnkEasyTextureNearClip(u0, v0, u1, v1, u2, v2, prev, cur, next, (Uint32 *)o);
            }
            p += skip;
            u0 = u1;
            v0 = v1;
            u1 = u2;
            v1 = v2;
            zp = zc;
            zc = zn;
            prev = cur;
            cur = next;
            k--;
        } while (k != 0);
        if (began != 0) {
            TBLOCK(o, next, u2, v2, 0xF0000000);
            draw += began + 1;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}
