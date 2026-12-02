/* nj_cnk_simple_td8e_near.c: the Simple textured, diffuse-coloured, environment-mapped strips' near clip of one triangle
   (nj_cnk_nearclip.c's sibling; njCnkSimpleTextureD8EnvClip and ...DbClip call it when a vertex is not in front). The three
   screen entries (nj_cnk_simple.h) become a scratch vertex of 10 words: screen x, y, 1/zn, the view x and y (from the
   screen position and zn), zn, the coordinates u and v (the entry's normal times 0.5 on the scrolled 0.5, nj_flags bit 17)
   and the entry's two colour words. The triangle is cut at the plane zn = 1.0: the vertices with zn over 1.0 stay and each
   edge that crosses it gets a vertex where it meets it (the view position there to the screen, 1/zn 1.0, u, v and the four
   bytes of each colour word interpolated, the product not rounded as the game's fmac does not). It is written as 3 or 4
   blocks (the first, the second, the fourth when there is one, the third, which has the end header). The NearClip one
   (not the Db) first drops the triangle when the determinant of the three views' (x, y, zn), times the sign it is given,
   is negative. nj_flags bit 16 drops the call. The frame's drawn polygon count grows by the vertices written. */
#include "sdk.h"
#include "nj_cnk_simple.h"

extern Float _nj_uv_scroll_u_;              /* 8C0DA498 */
extern Float _nj_uv_scroll_v_;              /* 8C0DA49C */

/* OUT = the colour at T between the colours P and C: each of its four bytes interpolated (the product not rounded) and cut
   back */
#define LERP_COL(OUT, T, P, C) { \
    Float pa_ = (Float)(Sint32)((P) >> 24), pr_ = (Float)(Sint32)(((P) >> 16) & 0xFF); \
    Float pg_ = (Float)(Sint32)(((P) >> 8) & 0xFF), pb_ = (Float)(Sint32)((P) & 0xFF); \
    Float ca_ = (Float)(Sint32)((C) >> 24), cr_ = (Float)(Sint32)(((C) >> 16) & 0xFF); \
    Float cg_ = (Float)(Sint32)(((C) >> 8) & 0xFF), cb_ = (Float)(Sint32)((C) & 0xFF); \
    Sint32 ia_ = (Sint32)CNK_FMAC((T), ca_ - pa_, pa_); \
    Sint32 ir_ = (Sint32)CNK_FMAC((T), cr_ - pr_, pr_); \
    Sint32 ig_ = (Sint32)CNK_FMAC((T), cg_ - pg_, pg_); \
    Sint32 ib_ = (Sint32)CNK_FMAC((T), cb_ - pb_, pb_); \
    (OUT) = ((Uint32)ia_ << 24) | ((Uint32)ir_ << 16) | ((Uint32)ig_ << 8) | (Uint32)ib_; \
}

/* the block of the scratch vertex S under the header H at the store-queue address O; O moves on */
#define NBLOCK(O, S, H) { \
    volatile Uint32 *x_ = SQ_PTR(O); \
    x_[0] = (H); x_[1] = ((Uint32 *)(S))[0]; x_[2] = ((Uint32 *)(S))[1]; x_[3] = ((Uint32 *)(S))[2]; \
    x_[4] = ((Uint32 *)(S))[6]; x_[5] = ((Uint32 *)(S))[7]; x_[6] = ((Uint32 *)(S))[8]; x_[7] = ((Uint32 *)(S))[9]; \
    SQ_SEND(x_); \
    (O) += 32; \
}

/* the whole cut, as a macro of the two routines (SIGN, the culling flag CULL): they differ only there, and one routine
   may not be named without an address */
#define TD8E_NEAR(SIGN, CULL) { \
    Float *in[3]; \
    Float L[3][10]; \
    Float W[4][10]; \
    Float su = 0.5f, sv = 0.5f; \
    Float cx = _nj_screen_.cx, cy = _nj_screen_.cy; \
    Float t, vx, vy, d; \
    Float *p, *q, *v; \
    Sint32 i, j, n; \
    Uint32 o = (Uint32)out; \
 \
    if (nj_flags & 0x10000) \
        return out; \
    if (nj_flags & 0x20000) { \
        su = _nj_uv_scroll_u_ + 0.5f; \
        sv = _nj_uv_scroll_v_ + 0.5f; \
    } \
    in[0] = a; \
    in[1] = b; \
    in[2] = c; \
    for (i = 0; i < 3; i++) { \
        v = in[i]; \
        L[i][0] = v[1]; \
        L[i][1] = v[2]; \
        L[i][2] = v[3]; \
        L[i][3] = (v[1] - cx) * v[0] * _nj_screen_.ooxad; \
        L[i][4] = (v[2] - cy) * v[0] * _nj_screen_.ooyad; \
        L[i][5] = v[0]; \
        L[i][6] = CNK_FMAC(0.5f, v[6], su); \
        L[i][7] = CNK_FMAC(0.5f, v[7], sv); \
        ((Uint32 *)L[i])[8] = ((Uint32 *)v)[4]; \
        ((Uint32 *)L[i])[9] = ((Uint32 *)v)[5]; \
    } \
    if (CULL) { \
        d = L[2][4] * (L[1][3] * L[0][5] - L[1][5] * L[0][3]); \
        d = CNK_FMAC(L[1][5] * L[0][4] - L[1][4] * L[0][5], L[2][3], d); \
        d = CNK_FMAC(L[1][4] * L[0][3] - L[1][3] * L[0][4], L[2][5], d); \
        if (0.0f > d * (SIGN)) \
            return out; \
    } \
    n = 0; \
    j = 2; \
    for (i = 0; i < 3; i++) { \
        p = L[j]; \
        q = L[i]; \
        if (!(p[5] > 1.0f) != !(q[5] > 1.0f)) { \
            t = (1.0f + -p[5]) / (q[5] - p[5]); \
            vx = CNK_FMAC(t, q[3] - p[3], p[3]); \
            vy = CNK_FMAC(t, q[4] - p[4], p[4]); \
            W[n][0] = CNK_FMAC(_nj_screen_.xad, vx, cx); \
            W[n][1] = CNK_FMAC(_nj_screen_.yad, vy, cy); \
            W[n][2] = 1.0f; \
            W[n][6] = CNK_FMAC(t, q[6] - p[6], p[6]); \
            W[n][7] = CNK_FMAC(t, q[7] - p[7], p[7]); \
            LERP_COL(((Uint32 *)W[n])[8], t, ((Uint32 *)p)[8], ((Uint32 *)q)[8]); \
            LERP_COL(((Uint32 *)W[n])[9], t, ((Uint32 *)p)[9], ((Uint32 *)q)[9]); \
            n++; \
        } \
        if (q[5] > 1.0f) { \
            W[n][0] = q[0]; \
            W[n][1] = q[1]; \
            W[n][2] = q[2]; \
            W[n][6] = q[6]; \
            W[n][7] = q[7]; \
            ((Uint32 *)W[n])[8] = ((Uint32 *)q)[8]; \
            ((Uint32 *)W[n])[9] = ((Uint32 *)q)[9]; \
            n++; \
        } \
        j = i; \
    } \
    NBLOCK(o, W[0], 0xE0000000); \
    NBLOCK(o, W[1], 0xE0000000); \
    if (n != 3) \
        NBLOCK(o, W[3], 0xE0000000); \
    NBLOCK(o, W[2], 0xF0000000); \
    _nj_draw_polygon_ += n; \
    return (Uint32 *)o; \
}

/* 8C05048C: njCnkSimpleTextureD8EnvDbNearClip(a, b, c, out): the triangle cut at the near plane (no culling) */
Uint32 *njCnkSimpleTextureD8EnvDbNearClip(Float *a, Float *b, Float *c, Uint32 *out)
{
    TD8E_NEAR(0.0f, 0)
}

/* 8C050B04: njCnkSimpleTextureD8EnvNearClip(sign, a, b, c, out): the same, dropping the triangle whose determinant times
   sign is negative */
Uint32 *njCnkSimpleTextureD8EnvNearClip(Float sign, Float *a, Float *b, Float *c, Uint32 *out)
{
    TD8E_NEAR(sign, 1)
}
