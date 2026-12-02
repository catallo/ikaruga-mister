/* nj_cnk_simple_td8e_db.c: the Simple chunk model's textured, diffuse-coloured, environment-mapped strips, double sided
   and not clipped (nj_cnk_simple_td8e.c's sibling): no triangle is culled, so every vertex of every strip is written, in
   order, under the header 0xE0000000 and the last under 0xF0000000. The coordinates are the entry's normal times 0.5 plus
   0.5 and the uv scroll (nj_flags bit 17), as there; the strips' own u and v are skipped. Both counts grow by the strips'
   vertices. */
#include "sdk.h"
#include "nj_cnk_simple.h"

extern Float _nj_uv_scroll_u_;              /* 8C0DA498 */
extern Float _nj_uv_scroll_v_;              /* 8C0DA49C */

/* the block of the entry E under header H at the store-queue address A, the coordinates (the normal times 0.5 on the
   scrolled 0.5, the product unrounded as the game's fmac); A moves on */
#define DBBLOCK(A, E, H, SU, SV) { \
    volatile Uint32 *x_ = SQ_PTR(A); \
    x_[0] = (H); x_[1] = cnk_bits((E)[1]); x_[2] = cnk_bits((E)[2]); x_[3] = cnk_bits((E)[3]); \
    x_[4] = cnk_bits(CNK_FMAC(0.5f, (E)[6], SU)); x_[5] = cnk_bits(CNK_FMAC(0.5f, (E)[7], SV)); \
    x_[6] = ((Uint32 *)(E))[4]; x_[7] = ((Uint32 *)(E))[5]; \
    SQ_SEND(x_); \
    (A) += 32; \
}

/* 8C0500A4: njCnkSimpleTextureD8EnvDb(strips, vbuf, flags, out) */
Uint32 *njCnkSimpleTextureD8EnvDb(Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 total = 0;
    Sint32 n;
    Float *e;
    Float su = 0.5f, sv = 0.5f;

    if (nj_flags & 0x20000) {
        su = _nj_uv_scroll_u_ + 0.5f;
        sv = _nj_uv_scroll_v_ + 0.5f;
    }
    do {
        n = *p++;
        e = vbuf + (*p++) * 8;
        p += 2;
        if (n < 0)
            n = -n;
        total += n;
        n -= 2;
        DBBLOCK(o, e, 0xE0000000, su, sv);
        e = vbuf + (*p++) * 8;
        p += 2;
        DBBLOCK(o, e, 0xE0000000, su, sv);
        e = vbuf + (*p++) * 8;
        p += 2 + skip;
        while (--n != 0) {
            DBBLOCK(o, e, 0xE0000000, su, sv);
            e = vbuf + (*p++) * 8;
            p += 2 + skip;
        }
        DBBLOCK(o, e, 0xF0000000, su, sv);
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += total;
    _nj_calc_polygon_ += total;
    return (Uint32 *)o;
}
