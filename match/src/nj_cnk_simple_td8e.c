/* nj_cnk_simple_td8e.c: the Simple chunk model's textured strips with a diffuse colour (D8) and the environment map (Env),
   not clipped: the sibling of nj_cnk_simple_strip.c's njCnkSimplePolygon. The strips' own u and v are skipped: each vertex's
   texture coordinates are made from the entry's view-space normal (words 6 and 7: x and minus y) as 0.5 * n + 0.5, plus
   the frame's uv scroll when nj_flags bit 17 is set (njCnkSimpleTextureD8Env; without it njCnkSimpleTextureD8EnvPlain). The
   triangles are culled as the polygon's (nj_flags bit 31 and the strip's sign flip the winding). A block: word 0 the
   header, 1 to 3 the entry's x, y, 1/zn, 4 and 5 u and v, 6 and 7 the entry's words 4 (colour) and 5. */
#include "sdk.h"
#include "nj_cnk_simple.h"

extern Float _nj_uv_scroll_u_;              /* 8C0DA498 */
extern Float _nj_uv_scroll_v_;              /* 8C0DA49C */

/* the block of the entry E under header H at the store-queue address A, u and v given; A moves on */
#define TEBLOCK(A, E, H, U, V) { \
    volatile Uint32 *x_ = SQ_PTR(A); \
    x_[0] = (H); x_[1] = cnk_bits((E)[1]); x_[2] = cnk_bits((E)[2]); x_[3] = cnk_bits((E)[3]); \
    x_[4] = cnk_bits(U); x_[5] = cnk_bits(V); x_[6] = ((Uint32 *)(E))[4]; x_[7] = ((Uint32 *)(E))[5]; \
    SQ_SEND(x_); \
    (A) += 32; \
}

/* the same, the coordinates the entry's normal times 0.5 plus 0.5 (each step rounded) */
#define TEBLOCK_N(A, E, H) TEBLOCK(A, E, H, (E)[6] * 0.5f + 0.5f, (E)[7] * 0.5f + 0.5f)

/* the same, with the scroll: fmac (the product 0.5 * n is exact) on the scrolled 0.5 */
#define TEBLOCK_S(A, E, H, SU, SV) TEBLOCK(A, E, H, CNK_FMAC(0.5f, (E)[6], SU), CNK_FMAC(0.5f, (E)[7], SV))

/* 8C04FC04: njCnkSimpleTextureD8EnvPlain (the SDK's _njCnkSimpleTextureD8Env)(strips, vbuf, flags, out): the facing triangles, without the scroll */
Uint32 *njCnkSimpleTextureD8EnvPlain(Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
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
        p += 2;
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
        v1 = vbuf + (*p++) * 8;
        p += 2;
        v2 = vbuf + (*p++) * 8;
        p += 2;
        for (;;) {
            cross = ((v1[1] - v0[1]) * (v2[2] - v1[2]) - (v1[2] - v0[2]) * (v2[1] - v1[1])) * sign;
            if (0.0f > cross) {
                if (run == 0) {
                    TEBLOCK_N(o, v0, 0xE0000000);
                    run++;
                }
                TEBLOCK_N(o, v1, 0xE0000000);
                run++;
            } else if (run != 0) {
                run++;
                TEBLOCK_N(o, v1, 0xF0000000);
                draw += run;
                run = 0;
            }
            sign = -sign;
            p += skip;
            n--;
            if (n == 0)
                break;
            v0 = v1;
            v1 = v2;
            v2 = vbuf + (*p++) * 8;
            p += 2;
        }
        if (run != 0) {
            TEBLOCK_N(o, v2, 0xF0000000);
            draw += run + 1;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}

/* 8C04F9C8: njCnkSimpleTextureD8Env(strips, vbuf, flags, out): with nj_flags bit 17 clear it is the routine above; set,
   the coordinates are scrolled by the frame's uv scroll */
Uint32 *njCnkSimpleTextureD8Env(Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    Sint32 nstrips, skip;
    Uint32 o;
    Sint32 draw = 0, calc = 0;
    Sint32 n, run;
    Float *v0, *v1, *v2;
    Float sign, cross, su, sv;
    Uint32 fl = nj_flags;

    if (!(fl & 0x20000))
        return njCnkSimpleTextureD8EnvPlain(p, vbuf, flags, out);
    nstrips = flags & 0x3FFF;
    skip = ((Uint32)flags >> 14) & 3;
    o = (Uint32)out;
    su = _nj_uv_scroll_u_ + 0.5f;
    sv = _nj_uv_scroll_v_ + 0.5f;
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
        p += 2;
        calc += n;
        n -= 2;
        v1 = vbuf + (*p++) * 8;
        p += 2;
        run = 0;
        do {
            v2 = vbuf + (*p++) * 8;
            p += 2;
            cross = ((v1[1] - v0[1]) * (v2[2] - v1[2]) - (v1[2] - v0[2]) * (v2[1] - v1[1])) * sign;
            if (0.0f > cross) {
                if (run == 0) {
                    TEBLOCK_S(o, v0, 0xE0000000, su, sv);
                    run++;
                }
                TEBLOCK_S(o, v1, 0xE0000000, su, sv);
                run++;
            } else if (run != 0) {
                TEBLOCK_S(o, v1, 0xF0000000, su, sv);
                run++;
                draw += run;
                run = 0;
            }
            p += skip;
            n--;
            v0 = v1;
            sign = -sign;
            v1 = v2;
        } while (n != 0);
        if (run != 0) {
            TEBLOCK_S(o, v2, 0xF0000000, su, sv);
            run++;
            draw += run;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}
