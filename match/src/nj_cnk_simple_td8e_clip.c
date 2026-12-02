/* nj_cnk_simple_td8e_clip.c: the Simple textured, diffuse-coloured, environment-mapped strips when some vertex may be behind
   the near clip (nj_cnk_simple_td8e.c and _db.c's clipping siblings). A triangle is walked on the entries' zn (word 0): when
   all three are over 1.0 it is in front and written as the unclipped routines do (the Clip one culls by the cross product,
   the DbClip one does not); otherwise it ends the strip and, if some zn is over 1.0, is cut by the NearClip routine
   (nj_cnk_simple_td8e_near.c). The uv scroll (nj_flags bit 17) is added to the coordinates, as there. */
#include "sdk.h"
#include "nj_cnk_simple.h"

extern Float _nj_uv_scroll_u_;              /* 8C0DA498 */
extern Float _nj_uv_scroll_v_;              /* 8C0DA49C */

Uint32 *njCnkSimpleTextureD8EnvNearClip(Float sign, Float *a, Float *b, Float *c, Uint32 *out);     /* 8C050B04 */
Uint32 *njCnkSimpleTextureD8EnvDbNearClip(Float *a, Float *b, Float *c, Uint32 *out);               /* 8C05048C */

#define CBLOCK(A, E, H, SU, SV) { \
    volatile Uint32 *x_ = SQ_PTR(A); \
    x_[0] = (H); x_[1] = cnk_bits((E)[1]); x_[2] = cnk_bits((E)[2]); x_[3] = cnk_bits((E)[3]); \
    x_[4] = cnk_bits(CNK_FMAC(0.5f, (E)[6], SU)); x_[5] = cnk_bits(CNK_FMAC(0.5f, (E)[7], SV)); \
    x_[6] = ((Uint32 *)(E))[4]; x_[7] = ((Uint32 *)(E))[5]; \
    SQ_SEND(x_); \
    (A) += 32; \
}

/* 8C04FDD8: njCnkSimpleTextureD8EnvClip(strips, vbuf, flags, out): the facing triangles in front, and the cut ones */
Uint32 *njCnkSimpleTextureD8EnvClip(Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 draw = 0, calc = 0;
    Sint32 n, run, near;
    Float *v0, *v1, *v2;
    Float sign, sign0, cross;
    Float su = 0.5f, sv = 0.5f;
    Uint32 fl = nj_flags;

    if (fl & 0x20000) {
        su = _nj_uv_scroll_u_ + 0.5f;
        sv = _nj_uv_scroll_v_ + 0.5f;
    }
    sign0 = 1.0f;
    if (fl & 0x80000000)
        sign0 = -1.0f;
    do {
        n = *p++;
        v0 = vbuf + (*p++) * 8;
        sign = sign0;
        if (n < 0) {
            sign = -sign0;
            n = -n;
        }
        calc += n;
        n -= 2;
        p += 2;
        v1 = vbuf + (*p++) * 8;
        p += 2;
        run = 0;
        do {
            v2 = vbuf + (*p++) * 8;
            p += 2;
            near = 0;
            if (v0[0] > 1.0f && v1[0] > 1.0f && v2[0] > 1.0f)
                cross = ((v1[1] - v0[1]) * (v2[2] - v1[2]) - (v1[2] - v0[2]) * (v2[1] - v1[1])) * sign;
            else {
                near = 1;
                cross = 1.0f;
            }
            if (0.0f > cross) {
                if (run == 0) {
                    CBLOCK(o, v0, 0xE0000000, su, sv);
                    run++;
                }
                CBLOCK(o, v1, 0xE0000000, su, sv);
                run++;
            } else if (run != 0) {
                CBLOCK(o, v1, 0xF0000000, su, sv);
                run++;
                draw += run;
                run = 0;
            }
            if (near && (v0[0] > 1.0f || v1[0] > 1.0f || v2[0] > 1.0f))
                o = (Uint32)njCnkSimpleTextureD8EnvNearClip(sign, v0, v1, v2, (Uint32 *)o);
            p += skip;
            n--;
            sign = -sign;
            v0 = v1;
            v1 = v2;
        } while (n != 0);
        if (run != 0) {
            CBLOCK(o, v2, 0xF0000000, su, sv);
            run++;
            draw += run;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}

/* 8C050218: njCnkSimpleTextureD8EnvDbClip(strips, vbuf, flags, out): as above, double sided (no culling) */
Uint32 *njCnkSimpleTextureD8EnvDbClip(Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 draw = 0, calc = 0;
    Sint32 n, run, near;
    Float *v0, *v1, *v2;
    Float su = 0.5f, sv = 0.5f;

    if (nj_flags & 0x20000) {
        su = _nj_uv_scroll_u_ + 0.5f;
        sv = _nj_uv_scroll_v_ + 0.5f;
    }
    do {
        n = *p++;
        v0 = vbuf + (*p++) * 8;
        if (n < 0)
            n = -n;
        calc += n;
        n -= 2;
        p += 2;
        v1 = vbuf + (*p++) * 8;
        p += 2;
        run = 0;
        do {
            v2 = vbuf + (*p++) * 8;
            p += 2;
            near = 0;
            if (!(v0[0] > 1.0f && v1[0] > 1.0f && v2[0] > 1.0f))
                near = 1;
            if (!near) {
                if (run == 0) {
                    CBLOCK(o, v0, 0xE0000000, su, sv);
                    run++;
                }
                CBLOCK(o, v1, 0xE0000000, su, sv);
                run++;
            } else if (run != 0) {
                CBLOCK(o, v1, 0xF0000000, su, sv);
                run++;
                draw += run;
                run = 0;
            }
            if (near && (v0[0] > 1.0f || v1[0] > 1.0f || v2[0] > 1.0f))
                o = (Uint32)njCnkSimpleTextureD8EnvDbNearClip(v0, v1, v2, (Uint32 *)o);
            p += skip;
            n--;
            v0 = v1;
            v1 = v2;
        } while (n != 0);
        if (run != 0) {
            CBLOCK(o, v2, 0xF0000000, su, sv);
            run++;
            draw += run;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}
