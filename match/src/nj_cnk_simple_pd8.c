/* nj_cnk_simple_pd8.c: the Simple chunk model's polygon strips with a diffuse colour (the vertices' fifth word is the colour
   as it is): njCnkSimplePolygonD8Clip, the sibling of nj_cnk_simple_poly.c's njCnkSimplePolygonClip (see there for the
   strips' walk). A block is: word 0 the header, 1 to 3 the entry's x, y, 1/zn, 6 its colour word (4, 5 and 7 are left). */
#include "sdk.h"
#include "nj_cnk_simple_pa.h"

/* the block of the entry E under the header H at the store-queue address A; A moves on */
#define D8BLOCK(A, E, H) { \
    volatile Uint32 *x_ = SQ_PTR(A); \
    x_[0] = (H); x_[1] = cnk_bits((E)[1]); x_[2] = cnk_bits((E)[2]); x_[3] = cnk_bits((E)[3]); \
    x_[6] = ((Uint32 *)(E))[4]; \
    SQ_SEND(x_); \
    (A) += 32; \
}

/* 8C049CA8: njCnkSimplePolygonD8Clip(strips, vbuf, flags, out): the facing triangles of a coloured polygon strip chunk,
   with the near clip: a triangle with a vertex whose zn
   is not over 1.0 is not written as it is, and if some vertex has zn over 1.0 it is cut by njCnkSimplePolygonD8NearClip */
Uint32 *njCnkSimplePolygonD8Clip(Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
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
            cut = 0;
            cross = 1.0f;
            if (v0[0] > 1.0f && v1[0] > 1.0f && v2[0] > 1.0f)
                cross = ((v1[1] - v0[1]) * (v2[2] - v1[2]) - (v1[2] - v0[2]) * (v2[1] - v1[1])) * sign;
            else
                cut = 1;
            if (0.0f > cross) {
                if (run == 0) {
                    D8BLOCK(o, v0, 0xE0000000);
                    run++;
                }
                D8BLOCK(o, v1, 0xE0000000);
                run++;
            } else {
                if (run != 0) {
                    run++;
                    D8BLOCK(o, v1, 0xF0000000);
                    draw += run;
                    run = 0;
                }
                if (cut && (v0[0] > 1.0f || v1[0] > 1.0f || v2[0] > 1.0f))
                    o = (Uint32)njCnkSimplePolygonD8NearClip(sign, v0, v1, v2, (Uint32 *)o);
            }
            n--;
            p += skip;
            v0 = v1;
            sign = -sign;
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
