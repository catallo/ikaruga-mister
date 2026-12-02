/* nj_cnk_nearclip.c: the Easy chunk model's near clip of one triangle (njCnkEasyPolygonNearClip, njCnkEasyTextureNearClip):
   a triangle of three screen-buffer entries (x, y, 1/zn, the fourth word) whose 1/zn is not all in front is cut at the
   plane where the distance (1 / the entry's 1/zn) is 1.0, and written as a strip of 3 or 4 blocks (the vertices in front
   stay, each edge that crosses the plane gets a vertex where it meets it). A triangle all outside one side of the screen
   (the outcodes' and) is dropped. The cut vertex's screen position is the view position at the plane (x, y over the
   distance, times the screen's scale: with the distance 1.0 only its centre is added), its 1/zn 1.0, the colour the
   fourth word (a float interpolated, or with the vertex type 0x23 the four bytes of a colour interpolated, the product
   not rounded as the game's fmac does not). nj_flat_model_flag_ makes the third vertex's fourth word the one of all.
   The blocks: the polygon's words 1, 2, 3 and 6 (x, y, 1/zn and the fourth word); the textured 1 to 5 the same and
   word 6 the fourth word, 7 it less 1.0, with u and v 4 and 5. The last block has the end header. */
#include "sdk.h"
#include "nj_cnk_multi.h"

extern Uint32 nj_cnk_vtype;                         /* 8C11F004 */
extern Uint32 _nj_flat_model_flag_;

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

/* 8C03F8EC: njCnkEasyPolygonNearClip(a, b, c, out): the triangle cut at the near plane, written as blocks at out; returns the
   next block */
Uint32 *njCnkEasyPolygonNearClip(Float *a, Float *b, Float *c, Uint32 *out)
{
    Float *in[3];
    Float L[3][8];                      /* x, y, 1/zn, view x, view y, distance, the fourth word */
    Uint32 slot[4][4];                  /* screen x, y, 1/zn (1.0 when cut), the fourth word */
    Float cx = _nj_screen_.cx, cy = _nj_screen_.cy;
    Float t, ox, oy;
    Float *p, *q;
    Sint32 i, n, pin, qin, oa, ob, oc;
    Uint32 o = (Uint32)out;

    if (nj_flags & 0x10000)
        return out;
    OUTCODE(oa, a);
    OUTCODE(ob, b);
    OUTCODE(oc, c);
    if (oa & ob & oc)
        return out;
    in[0] = a;
    in[1] = b;
    in[2] = c;
    for (i = 0; i < 3; i++) {
        Float *v = in[i];
        L[i][5] = 1.0f / v[2];
        L[i][0] = v[0];
        L[i][1] = v[1];
        L[i][2] = v[2];
        L[i][6] = v[3];
        L[i][3] = (v[0] - cx) * L[i][5];
        L[i][4] = (v[1] - cy) * L[i][5];
    }
    n = 0;
    p = L[2];
    pin = !(p[5] > 1.0f);
    for (i = 0; i < 3; i++) {
        q = L[i];
        qin = !(q[5] > 1.0f);
        if (pin != qin) {
            t = (1.0f + -p[5]) / (q[5] - p[5]);
            ox = CNK_FMAC(t, q[3] - p[3], p[3]);
            oy = CNK_FMAC(t, q[4] - p[4], p[4]);
            slot[n][0] = cnk_bits(cx + ox);
            slot[n][1] = cnk_bits(cy + oy);
            slot[n][2] = cnk_bits(1.0f);
            if (_nj_flat_model_flag_ == 0) {
                if (nj_cnk_vtype == 0x23) {
                    LERP_COL(slot[n][3], t, ((Uint32 *)p)[6], ((Uint32 *)q)[6]);
                } else
                    slot[n][3] = cnk_bits(CNK_FMAC(t, q[6] - p[6], p[6]));
            }
            n++;
        }
        if (qin == 0) {
            slot[n][0] = ((Uint32 *)q)[0];
            slot[n][1] = ((Uint32 *)q)[1];
            slot[n][2] = ((Uint32 *)q)[2];
            if (_nj_flat_model_flag_ == 0)
                slot[n][3] = ((Uint32 *)q)[6];
            n++;
        }
        p = q;
        pin = qin;
    }
    if (_nj_flat_model_flag_ != 0) {
        slot[2][3] = ((Uint32 *)L[2])[6];
        slot[3][3] = ((Uint32 *)L[2])[6];
    }
#define NC_PBLOCK(S, H) { \
    volatile Uint32 *x_ = (volatile Uint32 *)SQ_PTR(o); \
    x_[6] = (S)[3]; x_[3] = (S)[2]; x_[2] = (S)[1]; x_[1] = (S)[0]; \
    x_[0] = (H); \
    SQ_SEND(x_); \
    o += 32; \
}
    NC_PBLOCK(slot[0], 0xE0000000);
    NC_PBLOCK(slot[1], 0xE0000000);
    if (n != 3)
        NC_PBLOCK(slot[3], 0xE0000000);
    NC_PBLOCK(slot[2], 0xF0000000);
#undef NC_PBLOCK
    _nj_draw_polygon_ += n;
    return (Uint32 *)o;
}

/* 8C040C80: njCnkEasyTextureNearClip(u0, v0, u1, v1, u2, v2, a, b, c, out): the same for the textured strip; u, v of the
   vertices are the arguments (the cut vertices' interpolated); the blocks have word 4 u, 5 v, 6 the fourth word, 7 it less
   1.0 */
Uint32 *njCnkEasyTextureNearClip(Float u0, Float v0, Float u1, Float v1, Float u2, Float v2, Float *a, Float *b,
                                 Float *c, Uint32 *out)
{
    Float *in[3];
    Float L[3][9];                      /* the fourth word, v, u, 1/zn, y, x, view x, view y, distance */
    Uint32 slot[4][6];                  /* the fourth word, v, u, 1/zn (1.0 when cut), screen y, screen x */
    Float cx = _nj_screen_.cx, cy = _nj_screen_.cy;
    Float t;
    Float *p, *q;
    Sint32 i, n, pin, qin, oa, ob, oc;
    Uint32 o = (Uint32)out;

    if (nj_flags & 0x10000)
        return out;
    OUTCODE(oa, a);
    OUTCODE(ob, b);
    OUTCODE(oc, c);
    if (oa & ob & oc)
        return out;
    in[0] = a;
    in[1] = b;
    in[2] = c;
    for (i = 0; i < 3; i++) {
        Float *v = in[i];
        L[i][8] = 1.0f / v[2];
        ((Uint32 *)L[i])[0] = ((Uint32 *)v)[3];
        L[i][1] = i == 0 ? v0 : i == 1 ? v1 : v2;
        L[i][2] = i == 0 ? u0 : i == 1 ? u1 : u2;
        L[i][3] = v[2];
        L[i][4] = v[1];
        L[i][5] = v[0];
        L[i][6] = (v[0] - cx) * L[i][8];
        L[i][7] = (v[1] - cy) * L[i][8];
    }
    n = 0;
    p = L[2];
    pin = !(p[8] > 1.0f);
    for (i = 0; i < 3; i++) {
        q = L[i];
        qin = !(q[8] > 1.0f);
        if (pin != qin) {
            t = (1.0f + -p[8]) / (q[8] - p[8]);
            slot[n][5] = cnk_bits(CNK_FMAC(t, q[6] - p[6], p[6]) + cx);
            slot[n][4] = cnk_bits(CNK_FMAC(t, q[7] - p[7], p[7]) + cy);
            slot[n][3] = cnk_bits(1.0f);
            slot[n][2] = cnk_bits(CNK_FMAC(t, q[2] - p[2], p[2]));
            slot[n][1] = cnk_bits(CNK_FMAC(t, q[1] - p[1], p[1]));
            if (nj_cnk_vtype == 0x23) {
                LERP_COL(slot[n][0], t, ((Uint32 *)p)[0], ((Uint32 *)q)[0]);
            } else
                slot[n][0] = cnk_bits(CNK_FMAC(t, q[0] - p[0], p[0]));
            n++;
        }
        if (qin == 0) {
            slot[n][5] = ((Uint32 *)q)[5];
            slot[n][4] = ((Uint32 *)q)[4];
            slot[n][3] = ((Uint32 *)q)[3];
            slot[n][2] = ((Uint32 *)q)[2];
            slot[n][1] = ((Uint32 *)q)[1];
            slot[n][0] = ((Uint32 *)q)[0];
            n++;
        }
        p = q;
        pin = qin;
    }
    if (_nj_flat_model_flag_ != 0) {
        slot[2][0] = ((Uint32 *)L[2])[0];
        slot[3][0] = ((Uint32 *)L[2])[0];
    }
#define NC_TBLOCK(S, H) { \
    volatile Uint32 *x_ = (volatile Uint32 *)SQ_PTR(o); \
    x_[7] = cnk_bits(cnk_float((S)[0]) + -1.0f); x_[6] = (S)[0]; \
    x_[5] = (S)[1]; x_[4] = (S)[2]; x_[3] = (S)[3]; x_[2] = (S)[4]; x_[1] = (S)[5]; \
    x_[0] = (H); \
    SQ_SEND(x_); \
    o += 32; \
}
    NC_TBLOCK(slot[0], 0xE0000000);
    NC_TBLOCK(slot[1], 0xE0000000);
    if (n != 3)
        NC_TBLOCK(slot[3], 0xE0000000);
    NC_TBLOCK(slot[2], 0xF0000000);
#undef NC_TBLOCK
    _nj_draw_polygon_ += n;
    return (Uint32 *)o;
}
