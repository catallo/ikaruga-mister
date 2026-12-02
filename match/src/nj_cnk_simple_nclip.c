/* nj_cnk_simple_nclip.c: the near clips of the Simple chunk model's strip triangles, the nine that the Clip routines call
   when a vertex is not in front of the plane zn = 1.0 (the sibling of nj_cnk_simple_pnc.c and nj_cnk_simple_td8e_near.c):
   njCnkSimplePolygonD8NearClip, ...D8DbNearClip, ...DbNearClip, njCnkSimpleTextureNearClip, ...D8NearClip, ...D8DbNearClip,
   ...DbNearClip, njCnkSimpleTextureEnvNearClip, ...EnvDbNearClip.

   A triangle's three screen entries (32 bytes: zn, x, y, 1/zn, then the colour word or the intensity, the specular or the
   normal's texture part) become scratch vertices: screen x, y, 1/zn, the view x and y (from the screen position and zn; the
   D8 family divides them by the screen's scale first), zn, and the channels of the variant. The triangle is cut at the plane
   zn = 1.0: the vertices in front stay and each edge that crosses it gets a vertex where it meets it (the view position
   there to the screen, 1/zn 1.0, every channel interpolated: the colour words byte by byte, the product not rounded as the
   game's fmac does not). Each variant culls, lights and writes its channels as its own listing does (see each routine).
   Written as 3 or 4 blocks: the first, the second, the fourth when there is one, the third (the one with the end header).
   The Polygon blocks are word 0 the header, 1 to 3 x, y, 1/zn, 6 the colour or intensity; the Texture blocks add 4 and 5 the
   texture coordinates and 7 the specular or the second colour. nj_flags bit 16 drops the call (and the outcode test drops a
   triangle wholly past one side of the screen, in the variants that have it). The frame's drawn polygon count grows by the
   blocks written. */
#include "sdk.h"
#include "nj_cnk_simple_pa.h"
#include "nj_cnk_simple_tx.h"

extern Float _nj_uv_scroll_u_;              /* 8C0DA498 */
extern Float _nj_uv_scroll_v_;              /* 8C0DA49C */

/* the view position of the entry E into the scratch vertex L (channels 6 on are the caller's): x, y, 1/zn, the view x and
   y, zn; SCALED divides the view position by the screen's scale (the D8 family and the Db texture and environment ones) */
#define NCL_PREP(L, E, SCALED) { \
    Float cx_ = _nj_screen_.cx, cy_ = _nj_screen_.cy; \
    (L)[0] = (E)[1]; \
    (L)[1] = (E)[2]; \
    (L)[2] = (E)[3]; \
    (L)[5] = (E)[0]; \
    if (SCALED) { \
        (L)[3] = ((E)[1] - cx_) * (E)[0] * _nj_screen_.ooxad; \
        (L)[4] = ((E)[2] - cy_) * (E)[0] * _nj_screen_.ooyad; \
    } else { \
        (L)[3] = ((E)[1] - cx_) * (E)[0]; \
        (L)[4] = ((E)[2] - cy_) * (E)[0]; \
    } \
}

/* the determinant of the three view positions (x, y, zn) as the game's, the last two products fused */
#define NCL_DET(L, D) { \
    D = (L)[2][4] * ((L)[1][3] * (L)[0][5] - (L)[1][5] * (L)[0][3]); \
    D = CNK_FMAC((L)[1][5] * (L)[0][4] - (L)[1][4] * (L)[0][5], (L)[2][3], D); \
    D = CNK_FMAC((L)[1][4] * (L)[0][3] - (L)[1][3] * (L)[0][4], (L)[2][5], D); \
}

/* OUT = the colour at T between the colours P and C: each of its four bytes interpolated (the product not rounded) and cut
   back */
#define NCL_COL(OUT, T, P, C) { \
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

/* the cut: the scratch vertices L[0..2] (NCH channels from 6 on) to the blocks W[0..n-1], n set. CMASK bit k: channel 6 + k
   is a colour word (interpolated by bytes), else a float (interpolated linearly). An edge from the previous vertex p to
   the current q is cut where zn meets 1.0 when one of them is in front and the other is not; a vertex in front (zn over
   1.0) is copied. SCALED maps the cut's view position to the screen as the D8 family does. */
#define NCL_CUT(L, W, NCH, CMASK, SCALED, N) { \
    Sint32 i_, k_, j_ = 2; \
    Float *p_, *q_, t_, vx_, vy_; \
    Float cx_ = _nj_screen_.cx, cy_ = _nj_screen_.cy; \
    N = 0; \
    for (i_ = 0; i_ < 3; i_++) { \
        p_ = (L)[j_]; \
        q_ = (L)[i_]; \
        if (!(p_[5] > 1.0f) != !(q_[5] > 1.0f)) { \
            t_ = (1.0f + -p_[5]) / (q_[5] - p_[5]); \
            vx_ = CNK_FMAC(t_, q_[3] - p_[3], p_[3]); \
            vy_ = CNK_FMAC(t_, q_[4] - p_[4], p_[4]); \
            if (SCALED) { \
                (W)[N][0] = CNK_FMAC(_nj_screen_.xad, vx_, cx_); \
                (W)[N][1] = CNK_FMAC(_nj_screen_.yad, vy_, cy_); \
            } else { \
                (W)[N][0] = cx_ + vx_; \
                (W)[N][1] = cy_ + vy_; \
            } \
            (W)[N][2] = 1.0f; \
            for (k_ = 0; k_ < (NCH); k_++) { \
                if ((CMASK) & (1 << k_)) { \
                    NCL_COL(((Uint32 *)(W)[N])[6 + k_], t_, ((Uint32 *)p_)[6 + k_], ((Uint32 *)q_)[6 + k_]); \
                } else { \
                    (W)[N][6 + k_] = CNK_FMAC(t_, q_[6 + k_] - p_[6 + k_], p_[6 + k_]); \
                } \
            } \
            N++; \
        } \
        if (q_[5] > 1.0f) { \
            (W)[N][0] = q_[0]; \
            (W)[N][1] = q_[1]; \
            (W)[N][2] = q_[2]; \
            for (k_ = 0; k_ < (NCH); k_++) \
                ((Uint32 *)(W)[N])[6 + k_] = ((Uint32 *)q_)[6 + k_]; \
            N++; \
        } \
        j_ = i_; \
    } \
}

/* the block of the cut vertex W under the header H at the store-queue address O; O moves on. TEX: the texture words too */
#define NCL_BLOCK(O, W, H, TEX) { \
    volatile Uint32 *x_ = SQ_PTR(O); \
    x_[0] = (H); \
    x_[1] = cnk_bits((W)[0]); x_[2] = cnk_bits((W)[1]); x_[3] = cnk_bits((W)[2]); \
    if (TEX) { \
        x_[4] = ((Uint32 *)(W))[6]; x_[5] = ((Uint32 *)(W))[7]; \
        x_[6] = ((Uint32 *)(W))[8]; x_[7] = ((Uint32 *)(W))[9]; \
    } else { \
        x_[6] = ((Uint32 *)(W))[6]; \
    } \
    SQ_SEND(x_); \
    (O) += 32; \
}

/* the blocks of a cut of N (3 or 4) vertices: the first two, the fourth when there is one, the third with the end header */
#define NCL_EMIT(O, W, N, TEX) { \
    NCL_BLOCK(O, W[0], 0xE0000000, TEX); \
    NCL_BLOCK(O, W[1], 0xE0000000, TEX); \
    if (N != 3) \
        NCL_BLOCK(O, W[3], 0xE0000000, TEX); \
    NCL_BLOCK(O, W[2], 0xF0000000, TEX); \
}

/* the culls: CULL 1 drops a triangle whose determinant times the sign is negative (the D8 family); CULL 2 one whose
   determinant times the sign is over 0 (the polygon and texture ones); the outcode test drops one wholly past one side */
#define NCL_CULL(D, SIGN, CULL) { \
    if (CULL == 1 && 0.0f > (D) * (SIGN)) \
        return out; \
    if (CULL == 2 && (D) * (SIGN) > 0.0f) \
        return out; \
}

#define NCL_OUTCODE() { \
    Sint32 oa_, ob_, oc_; \
    SOUTCODE(oa_, a); \
    SOUTCODE(ob_, b); \
    SOUTCODE(oc_, c); \
    if (oa_ & ob_ & oc_) \
        return out; \
}

/* the Db lighting of entry E: the intensity plus the ambient when the triangle faces the viewer (D >= 0), minus it when it does
   not; at least the ambient. SPEC: the specular (negated for the back) */
#define NCL_DB_I(E, D, SGN, AMB) (((D) * (SGN) >= 0.0f) ? (AMB) + (E)[4] : (AMB) - (E)[4])
#define NCL_DB_S(E, D, SGN) (((D) * (SGN) >= 0.0f) ? (E)[5] : -(E)[5])

/* the ambient's floor: a value under it is the ambient */
#define NCL_FLOOR(V, AMB) { \
    if ((V) < (AMB)) \
        (V) = (AMB); \
}

/* the texture coordinates of the environment-mapped entry E: the normal times 0.5 on the scroll (SU, SV: 0.5 each, or the
   scroll plus 0.5 with nj_flags bit 17) */
#define NCL_ENV_UV(E, SU, SV, U, V) { \
    U = (E)[6] * 0.5f + (SU); \
    V = (E)[7] * 0.5f + (SV); \
}

/* the entry E's word W (its colour, or its specular) as the bits of the channel K of the scratch vertex L */
#define NCL_COLOUR(L, E, W, K) (((Uint32 *)(L))[K] = ((Uint32 *)(E))[W])

/* 8C04AE54: njCnkSimplePolygonD8NearClip(sign, a, b, c, out): the triangle cut at the near plane, dropped when facing away
   (CULL 1); its colour word interpolated by bytes */
Uint32 *njCnkSimplePolygonD8NearClip(Float sign, Float *a, Float *b, Float *c, Uint32 *out)
{
    Float *e[3];
    Float L[3][10], W[4][10], d;
    Sint32 i, n;
    Uint32 o = (Uint32)out;

    if (nj_flags & 0x10000)
        return out;
    e[0] = a;
    e[1] = b;
    e[2] = c;
    for (i = 0; i < 3; i++) {
        NCL_PREP(L[i], e[i], 1);
        NCL_COLOUR(L[i], e[i], 4, 6);
    }
    NCL_DET(L, d);
    NCL_CULL(d, sign, 1);
    NCL_CUT(L, W, 1, 0x1, 1, n);
    NCL_EMIT(o, W, n, 0);
    _nj_draw_polygon_ += n;
    return (Uint32 *)o;
}

/* 8C04A1A0: njCnkSimplePolygonD8DbNearClip(a, b, c, out): the same, no culling (the double-sided one) */
Uint32 *njCnkSimplePolygonD8DbNearClip(Float *a, Float *b, Float *c, Uint32 *out)
{
    Float *e[3];
    Float L[3][10], W[4][10];
    Sint32 i, n;
    Uint32 o = (Uint32)out;

    if (nj_flags & 0x10000)
        return out;
    e[0] = a;
    e[1] = b;
    e[2] = c;
    for (i = 0; i < 3; i++) {
        NCL_PREP(L[i], e[i], 1);
        NCL_COLOUR(L[i], e[i], 4, 6);
    }
    NCL_CUT(L, W, 1, 0x1, 1, n);
    NCL_EMIT(o, W, n, 0);
    _nj_draw_polygon_ += n;
    return (Uint32 *)o;
}

/* 8C04B888: njCnkSimplePolygonDbNearClip(ambient, sign, a, b, c, out): the double-sided polygon's near clip: no culling; a
   vertex's intensity is its entry's plus the ambient when the triangle faces the viewer (the determinant times the sign not
   under 0), minus it when not, and at least the ambient */
Uint32 *njCnkSimplePolygonDbNearClip(Float ambient, Float sign, Float *a, Float *b, Float *c, Uint32 *out)
{
    Float *e[3];
    Float L[3][10], W[4][10], d;
    Sint32 i, n;
    Uint32 o = (Uint32)out;

    if (nj_flags & 0x10000)
        return out;
    e[0] = a;
    e[1] = b;
    e[2] = c;
    for (i = 0; i < 3; i++) {
        NCL_PREP(L[i], e[i], 1);
    }
    NCL_DET(L, d);
    for (i = 0; i < 3; i++) {
        L[i][6] = NCL_DB_I(e[i], d, sign, ambient);
        NCL_FLOOR(L[i][6], ambient);
    }
    NCL_CUT(L, W, 1, 0x0, 1, n);
    NCL_EMIT(o, W, n, 0);
    _nj_draw_polygon_ += n;
    return (Uint32 *)o;
}

/* 8C054844: njCnkSimpleTextureNearClip(u0, v0, u1, v1, u2, v2, ambient, sign, a, b, c, out): the textured triangle cut at
   the near plane (the outcode test, then the culling as the polygon's); the intensity is the entry's plus the ambient, at
   least the ambient; the specular is the entry's */
Uint32 *njCnkSimpleTextureNearClip(Float u0, Float v0, Float u1, Float v1, Float u2, Float v2, Float ambient, Float sign,
                                   Float *a, Float *b, Float *c, Uint32 *out)
{
    Float *e[3];
    Float uu[3], vv[3];
    Float L[3][10], W[4][10], d;
    Sint32 i, n;
    Uint32 o = (Uint32)out;

    if (nj_flags & 0x10000)
        return out;
    NCL_OUTCODE();
    e[0] = a;
    e[1] = b;
    e[2] = c;
    uu[0] = u0; vv[0] = v0;
    uu[1] = u1; vv[1] = v1;
    uu[2] = u2; vv[2] = v2;
    for (i = 0; i < 3; i++) {
        NCL_PREP(L[i], e[i], 0);
        L[i][6] = uu[i];
        L[i][7] = vv[i];
        L[i][8] = e[i][4] + ambient;
        NCL_FLOOR(L[i][8], ambient);
        L[i][9] = e[i][5];
    }
    NCL_DET(L, d);
    NCL_CULL(d, sign, 2);
    NCL_CUT(L, W, 4, 0x0, 0, n);
    NCL_EMIT(o, W, n, 1);
    _nj_draw_polygon_ += n;
    return (Uint32 *)o;
}

/* 8C0511CC: njCnkSimpleTextureD8NearClip(u0, v0, u1, v1, u2, v2, sign, a, b, c, out): the diffuse-coloured textured one (CULL
   1, scaled view positions, no outcode test); both colour words interpolated by bytes */
Uint32 *njCnkSimpleTextureD8NearClip(Float u0, Float v0, Float u1, Float v1, Float u2, Float v2, Float sign, Float *a,
                                     Float *b, Float *c, Uint32 *out)
{
    Float *e[3];
    Float uu[3], vv[3];
    Float L[3][10], W[4][10], d;
    Sint32 i, n;
    Uint32 o = (Uint32)out;

    if (nj_flags & 0x10000)
        return out;
    e[0] = a;
    e[1] = b;
    e[2] = c;
    uu[0] = u0; vv[0] = v0;
    uu[1] = u1; vv[1] = v1;
    uu[2] = u2; vv[2] = v2;
    for (i = 0; i < 3; i++) {
        NCL_PREP(L[i], e[i], 1);
        L[i][6] = uu[i];
        L[i][7] = vv[i];
        NCL_COLOUR(L[i], e[i], 4, 8);
        NCL_COLOUR(L[i], e[i], 5, 9);
    }
    NCL_DET(L, d);
    NCL_CULL(d, sign, 1);
    NCL_CUT(L, W, 4, 0xC, 1, n);
    NCL_EMIT(o, W, n, 1);
    _nj_draw_polygon_ += n;
    return (Uint32 *)o;
}

/* 8C04F398: njCnkSimpleTextureD8DbNearClip(u0, v0, u1, v1, u2, v2, a, b, c, out): the same, double-sided: no culling */
Uint32 *njCnkSimpleTextureD8DbNearClip(Float u0, Float v0, Float u1, Float v1, Float u2, Float v2, Float *a, Float *b,
                                       Float *c, Uint32 *out)
{
    Float *e[3];
    Float uu[3], vv[3];
    Float L[3][10], W[4][10];
    Sint32 i, n;
    Uint32 o = (Uint32)out;

    if (nj_flags & 0x10000)
        return out;
    e[0] = a;
    e[1] = b;
    e[2] = c;
    uu[0] = u0; vv[0] = v0;
    uu[1] = u1; vv[1] = v1;
    uu[2] = u2; vv[2] = v2;
    for (i = 0; i < 3; i++) {
        NCL_PREP(L[i], e[i], 1);
        L[i][6] = uu[i];
        L[i][7] = vv[i];
        NCL_COLOUR(L[i], e[i], 4, 8);
        NCL_COLOUR(L[i], e[i], 5, 9);
    }
    NCL_CUT(L, W, 4, 0xC, 1, n);
    NCL_EMIT(o, W, n, 1);
    _nj_draw_polygon_ += n;
    return (Uint32 *)o;
}

/* 8C051EC8: njCnkSimpleTextureDbNearClip(u0, v0, u1, v1, u2, v2, ambient, sign, a, b, c, out): the double-sided textured one:
   no culling, the intensity plus or minus the ambient by the facing (as the polygon's), the specular negated for the back */
Uint32 *njCnkSimpleTextureDbNearClip(Float u0, Float v0, Float u1, Float v1, Float u2, Float v2, Float ambient, Float sign,
                                     Float *a, Float *b, Float *c, Uint32 *out)
{
    Float *e[3];
    Float uu[3], vv[3];
    Float L[3][10], W[4][10], d;
    Sint32 i, n;
    Uint32 o = (Uint32)out;

    if (nj_flags & 0x10000)
        return out;
    e[0] = a;
    e[1] = b;
    e[2] = c;
    uu[0] = u0; vv[0] = v0;
    uu[1] = u1; vv[1] = v1;
    uu[2] = u2; vv[2] = v2;
    for (i = 0; i < 3; i++) {
        NCL_PREP(L[i], e[i], 1);
        L[i][6] = uu[i];
        L[i][7] = vv[i];
    }
    NCL_DET(L, d);
    for (i = 0; i < 3; i++) {
        L[i][8] = NCL_DB_I(e[i], d, sign, ambient);
        NCL_FLOOR(L[i][8], ambient);
        L[i][9] = NCL_DB_S(e[i], d, sign);
    }
    NCL_CUT(L, W, 4, 0x0, 1, n);
    NCL_EMIT(o, W, n, 1);
    _nj_draw_polygon_ += n;
    return (Uint32 *)o;
}

/* 8C0542C8: njCnkSimpleTextureEnvNearClip(ambient, sign, a, b, c, out): the environment-mapped one: the outcode test, the
   culling (CULL 2), the view positions unscaled; the texture coordinates from the entries' normals (scrolled with nj_flags
   bit 17), the intensity as the Texture's */
Uint32 *njCnkSimpleTextureEnvNearClip(Float ambient, Float sign, Float *a, Float *b, Float *c, Uint32 *out)
{
    Float *e[3];
    Float su = 0.5f, sv = 0.5f;
    Float L[3][10], W[4][10], d;
    Sint32 i, n;
    Uint32 o = (Uint32)out;

    if (nj_flags & 0x10000)
        return out;
    NCL_OUTCODE();
    if (nj_flags & 0x20000) {
        su = _nj_uv_scroll_u_ + 0.5f;
        sv = _nj_uv_scroll_v_ + 0.5f;
    }
    e[0] = a;
    e[1] = b;
    e[2] = c;
    for (i = 0; i < 3; i++) {
        NCL_PREP(L[i], e[i], 0);
        NCL_ENV_UV(e[i], su, sv, L[i][6], L[i][7]);
        L[i][8] = e[i][4] + ambient;
        NCL_FLOOR(L[i][8], ambient);
        L[i][9] = e[i][5];
    }
    NCL_DET(L, d);
    NCL_CULL(d, sign, 2);
    NCL_CUT(L, W, 4, 0x0, 0, n);
    NCL_EMIT(o, W, n, 1);
    _nj_draw_polygon_ += n;
    return (Uint32 *)o;
}

/* 8C053E04: njCnkSimpleTextureEnvDbNearClip(ambient, sign, a, b, c, out): the double-sided environment-mapped one: no outcode
   test, no culling; the intensity and the specular as the Db's, the view positions scaled */
Uint32 *njCnkSimpleTextureEnvDbNearClip(Float ambient, Float sign, Float *a, Float *b, Float *c, Uint32 *out)
{
    Float *e[3];
    Float su = 0.5f, sv = 0.5f;
    Float L[3][10], W[4][10], d;
    Sint32 i, n;
    Uint32 o = (Uint32)out;

    if (nj_flags & 0x10000)
        return out;
    if (nj_flags & 0x20000) {
        su = _nj_uv_scroll_u_ + 0.5f;
        sv = _nj_uv_scroll_v_ + 0.5f;
    }
    e[0] = a;
    e[1] = b;
    e[2] = c;
    for (i = 0; i < 3; i++) {
        NCL_PREP(L[i], e[i], 1);
        NCL_ENV_UV(e[i], su, sv, L[i][6], L[i][7]);
    }
    NCL_DET(L, d);
    for (i = 0; i < 3; i++) {
        L[i][8] = NCL_DB_I(e[i], d, sign, ambient);
        NCL_FLOOR(L[i][8], ambient);
        L[i][9] = NCL_DB_S(e[i], d, sign);
    }
    NCL_CUT(L, W, 4, 0x0, 1, n);
    NCL_EMIT(o, W, n, 1);
    _nj_draw_polygon_ += n;
    return (Uint32 *)o;
}
