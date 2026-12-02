/* nj_cnk_simple_pdb.c: the Simple chunk model's double-sided polygon strips with lighting (njCnkSimplePolygonDb and
   DbClip): no triangle is culled; a triangle facing the viewer (the cross product, times the winding's sign, under 0) is
   written lit as it is (the strip's "front" run), one facing away lit with the intensity negated (the "back" run): each
   kind of triangle ends the other's run (the last vertex under the end header) and begins its own (the strip's first
   vertex when not begun, then the second). A block is: word 0 the header, 1 to 3 the entry's x, y, 1/zn, 6 the entry's
   intensity plus the ambient (at least the ambient; the negated intensity for the back) and 7 its specular (negated for the
   back). The frame's polygon counts (drawn: the blocks written; calculated: the strips' vertices) grow. DbClip is the
   same with the near clip: a triangle with a vertex whose zn is under 1.0 ends the run and, if some vertex is
   in front, goes to njCnkSimplePolygonDbNearClip. */
#include "sdk.h"
#include "nj_cnk_simple_pa.h"

/* the front block of the entry E under the header H at the store-queue address A; A moves on */
#define DBFRONT(A, E, H, AMB) { \
    volatile Uint32 *x_ = SQ_PTR(A); \
    Float w_ = (E)[4] + (AMB); \
    if ((AMB) > w_) \
        w_ = (AMB); \
    x_[0] = (H); x_[1] = cnk_bits((E)[1]); x_[2] = cnk_bits((E)[2]); x_[3] = cnk_bits((E)[3]); \
    x_[6] = cnk_bits(w_); x_[7] = cnk_bits((E)[5]); \
    SQ_SEND(x_); \
    (A) += 32; \
}

/* the back block: the intensity and the specular negated */
#define DBBACK(A, E, H, AMB) { \
    volatile Uint32 *x_ = SQ_PTR(A); \
    Float w_ = -(E)[4] + (AMB); \
    if ((AMB) > w_) \
        w_ = (AMB); \
    x_[0] = (H); x_[1] = cnk_bits((E)[1]); x_[2] = cnk_bits((E)[2]); x_[3] = cnk_bits((E)[3]); \
    x_[6] = cnk_bits(w_); x_[7] = cnk_bits(-(E)[5]); \
    SQ_SEND(x_); \
    (A) += 32; \
}

/* the cross product of the triangle's screen positions, times the sign */
#define DBCROSS(V0, V1, V2, SIGN) \
    (((V0)[2] - (V1)[2]) * ((V2)[1] - (V1)[1]) - ((V2)[2] - (V1)[2]) * ((V0)[1] - (V1)[1])) * (SIGN)

/* 8C04B2A8: njCnkSimplePolygonDb(ambient, strips, vbuf, flags, out): returns the next block */
Uint32 *njCnkSimplePolygonDb(Float ambient, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 draw = 0, calc = 0;
    Sint32 n, front, back;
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
        calc += n;
        n -= 2;
        front = 0;
        back = 0;
        v1 = vbuf + (*p++) * 8;
        do {
            v2 = vbuf + (*p++) * 8;
            cross = DBCROSS(v0, v1, v2, sign);
            sign = -sign;
            if (0.0f > cross) {
                if (back != 0) {
                    back++;
                    DBBACK(o, v1, 0xF0000000, ambient);
                    draw += back;
                    back = 0;
                }
                if (front == 0) {
                    DBFRONT(o, v0, 0xE0000000, ambient);
                    front++;
                }
                DBFRONT(o, v1, 0xE0000000, ambient);
                front++;
            } else {
                if (front != 0) {
                    front++;
                    DBFRONT(o, v1, 0xF0000000, ambient);
                    draw += front;
                    front = 0;
                }
                if (back == 0) {
                    DBBACK(o, v0, 0xE0000000, ambient);
                    back++;
                }
                DBBACK(o, v1, 0xE0000000, ambient);
                back++;
            }
            n--;
            p += skip;
            v0 = v1;
            v1 = v2;
        } while (n != 0);
        if (front != 0) {
            DBFRONT(o, v2, 0xF0000000, ambient);
            draw += front + 1;
        } else if (back != 0) {
            DBBACK(o, v2, 0xF0000000, ambient);
            draw += back + 1;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}

/* 8C04B534: njCnkSimplePolygonDbClip(ambient, strips, vbuf, flags, out): as Db, with the near clip */
Uint32 *njCnkSimplePolygonDbClip(Float ambient, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 draw = 0, calc = 0;
    Sint32 n, front, back;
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
        calc += n;
        n -= 2;
        front = 0;
        back = 0;
        v1 = vbuf + (*p++) * 8;
        do {
            v2 = vbuf + (*p++) * 8;
            if (1.0f > v0[0] || 1.0f > v1[0] || 1.0f > v2[0]) {
                if (front != 0) {
                    DBFRONT(o, v1, 0xF0000000, ambient);
                    draw += front + 1;
                } else if (back != 0) {
                    DBBACK(o, v1, 0xF0000000, ambient);
                    draw += back + 1;
                }
                front = 0;
                back = 0;
                if (v0[0] > 1.0f || v1[0] > 1.0f || !(1.0f > v2[0]))
                    o = (Uint32)njCnkSimplePolygonDbNearClip(ambient, sign, v0, v1, v2, (Uint32 *)o);
            } else {
                cross = DBCROSS(v0, v1, v2, sign);
                if (0.0f > cross) {
                    if (back != 0) {
                        back++;
                        DBBACK(o, v1, 0xF0000000, ambient);
                        draw += back;
                        back = 0;
                    }
                    if (front == 0) {
                        DBFRONT(o, v0, 0xE0000000, ambient);
                        front++;
                    }
                    DBFRONT(o, v1, 0xE0000000, ambient);
                    front++;
                } else {
                    if (front != 0) {
                        front++;
                        DBFRONT(o, v1, 0xF0000000, ambient);
                        draw += front;
                        front = 0;
                    }
                    if (back == 0) {
                        DBBACK(o, v0, 0xE0000000, ambient);
                        back++;
                    }
                    DBBACK(o, v1, 0xE0000000, ambient);
                    back++;
                }
            }
            sign = -sign;
            n--;
            p += skip;
            v0 = v1;
            v1 = v2;
        } while (n != 0);
        if (front != 0) {
            DBFRONT(o, v2, 0xF0000000, ambient);
            draw += front + 1;
        } else if (back != 0) {
            DBBACK(o, v2, 0xF0000000, ambient);
            draw += back + 1;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}
