/* nj_cnk_simple_mnclip.c: the Simple multi-light chunk model's near clips, the triangles with a vertex behind the near plane
   (zn not over 1.0) that the Clip strips cut at the plane: njCnkSimpleMultiPolygonNearClip (the plain strips' cut), the
   textured ones njCnkSimpleMultiTextureNearClip (colour and texture coordinates from the set's colour factors) and its Diff,
   DiffEnv and Env forms. The entries are the 64-byte screen-vertex buffer's (nj_cnk_simple_mpoly.c's): word 0 zn, 1 and 2
   screen x and y, 3 1/zn, 4 to 7 the colour words, 8 and 9 the view-space x and y, 10 and 11 the normal, the rest junk.
   A cut vertex's screen position is its view position interpolated along the edge, times the screen's scale (xad, yad)
   and plus its centre (cx, cy); its colour words are interpolated the same way. The routines write the cut triangle as
   a strip of 3 or 4 blocks (the last one with the end header), and the frame's drawn count grows by the blocks. */
#include "sdk.h"
#include "nj_cnk_multi.h"
#include "nj_cnk_simple_mnclip.h"

extern Uint32 _nj_flat_model_flag_;         /* 8C0DA478: 0 for the interpolated colours; else the colours are the last vertex's */

/* a cut or in-front entry's block of the plain form: slot S (x, y, 1/zn, then the colour terms word 5, 6, 7 and the alpha
   word 4 times m0) under header H at store-queue address O; O moves on */
#define MNC_BLOCK(O, S, H) { \
    volatile Uint32 *x_ = (volatile Uint32 *)SQ_PTR(O); \
    x_[0] = (H); x_[1] = (S)[0]; x_[2] = (S)[1]; x_[3] = (S)[2]; x_[4] = (S)[6]; x_[5] = (S)[3]; x_[6] = (S)[4]; \
    x_[7] = (S)[5]; \
    SQ_SEND(x_); \
    (O) += 32; \
}

/* 8C045518: njCnkSimpleMultiPolygonNearClip(m0, m1, m2, m3, o0, o1, o2, a, b, c, out): the triangle of entries a, b, c cut at
   the plane zn = 1.0 and written as 3 or 4 blocks (the colour terms as nj_cnk_mpoly.c's NearClip gives them: word 5 times m1
   plus o0, word 6 times m2 plus o1, word 7 times m3 plus o2, word 4 times m0). The triangle is not culled. With nj_flags
   bit 16 set nothing is written. Returns the next block. */
Uint32 *njCnkSimpleMultiPolygonNearClip(Float m0, Float m1, Float m2, Float m3, Float o0, Float o1, Float o2, Float *a, Float *b,
                                        Float *c, Uint32 *out)
{
    Float *e[3];
    Uint32 slot[4][7];                  /* screen x, y, 1 / zn, then the colour terms word 5, 6, 7 and word 4 */
    Float cx = _nj_screen_.cx, cy = _nj_screen_.cy, xad = _nj_screen_.xad, yad = _nj_screen_.yad;
    Float t, ox, oy, i4, i5, i6, i7;
    Float *pe, *ce;
    Sint32 i, prev, n;
    Uint32 o = (Uint32)out;

    if (nj_flags & 0x10000)
        return out;
    e[0] = a;
    e[1] = b;
    e[2] = c;
    n = 0;
    prev = 2;
    for (i = 0; i < 3; i++) {
        pe = e[prev];
        ce = e[i];
        if ((!(pe[0] > 1.0f)) != (!(ce[0] > 1.0f))) {
            t = (1.0f + -pe[0]) / (ce[0] - pe[0]);
            ox = t * (ce[8] - pe[8]) + pe[8];
            oy = t * (ce[9] - pe[9]) + pe[9];
            slot[n][0] = cnk_bits(ox * xad + cx);
            slot[n][1] = cnk_bits(oy * yad + cy);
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
    MNC_BLOCK(o, slot[0], 0xE0000000);
    MNC_BLOCK(o, slot[1], 0xE0000000);
    if (n != 3)
        MNC_BLOCK(o, slot[3], 0xE0000000);
    MNC_BLOCK(o, slot[2], 0xF0000000);
    _nj_draw_polygon_ += n;
    return (Uint32 *)o;
}

extern Float _nj_uv_scroll_u_;              /* 8C0DA498 */
extern Float _nj_uv_scroll_v_;              /* 8C0DA49C */

/* a cut or in-front vertex's two blocks at O (the header H, then the colour block at O + 32; O moves on by 64): the header
   block is the header, x, y, 1 / zn, u and v (words 0 to 5 of the slot S); the colour block is the slot's words 5 to 11 (the
   colour words 4 to 7, then the entry's words 13 to 15), its word 4 never written: the game leaves that word of the queue */
#define MNT_BLOCK(O, S, H) { \
    volatile Uint32 *x_ = SQ_PTR(O); \
    x_[0] = (H); x_[1] = (S)[0]; x_[2] = (S)[1]; x_[3] = (S)[2]; x_[4] = (S)[3]; x_[5] = (S)[4]; \
    SQ_SEND(x_); \
    x_ = SQ_PTR((O) + 32); \
    x_[0] = (S)[5]; x_[1] = (S)[6]; x_[2] = (S)[7]; x_[3] = (S)[8]; x_[5] = (S)[9]; x_[6] = (S)[10]; x_[7] = (S)[11]; \
    SQ_SEND(x_); \
    (O) += 64; \
}

/* a cut-triangle vertex of the textured forms: its entry and its texture coordinates, as the three vertices are kept */
typedef struct {
    Float *p;
    Float u, v;
} MNC_VX;

/* the colour words of an entry E as the plain textured and environment forms have them, into the slot S: word 4 times M0,
   words 5 to 7 plus O0 to O2, words 13 to 15 as they are (the in-front vertices, and the flat model's last vertex) */
#define MNT_COLS_TX(S, E, M0, O0, O1, O2) { \
    (S)[5] = cnk_bits((E)[4] * (M0)); (S)[6] = cnk_bits((E)[5] + (O0)); \
    (S)[7] = cnk_bits((E)[6] + (O1)); (S)[8] = cnk_bits((E)[7] + (O2)); \
    (S)[9] = ((Uint32 *)(E))[13]; (S)[10] = ((Uint32 *)(E))[14]; (S)[11] = ((Uint32 *)(E))[15]; \
}

/* the same for the Diff forms: words 5 to 7 times M1 to M3 plus O0 to O2 (the game's fmac) */
#define MNT_COLS_DF(S, E, M0, M1, M2, M3, O0, O1, O2) { \
    (S)[5] = cnk_bits((E)[4] * (M0)); (S)[6] = cnk_bits(CNK_FMAC((M1), (E)[5], (O0))); \
    (S)[7] = cnk_bits(CNK_FMAC((M2), (E)[6], (O1))); (S)[8] = cnk_bits(CNK_FMAC((M3), (E)[7], (O2))); \
    (S)[9] = ((Uint32 *)(E))[13]; (S)[10] = ((Uint32 *)(E))[14]; (S)[11] = ((Uint32 *)(E))[15]; \
}

/* 8C048864: njCnkSimpleMultiTextureNearClip(u0, v0, u1, v1, u2, v2, m0, o0, o1, o2, a, b, c, out): the triangle of entries
   a, b, c cut at the plane zn = 1.0 with the textured vertices' u and v (the cut ones interpolated along the edge) and the
   colour words as the plain textured form has them (word 4 times m0, words 5 to 7 plus o0 to o2); o1 and o2 are the caller's
   stack words. With nj_flags bit 16 set nothing is written. The flat model flag leaves the colour words of the first two
   vertices as the stack has them. Returns the next block. */
Uint32 *njCnkSimpleMultiTextureNearClip(Float u0, Float v0, Float u1, Float v1, Float u2, Float v2, Float m0, Float o0,
                                        Float o1, Float o2, Float *a, Float *b, Float *c, Uint32 *out)
{
    MNC_VX vx[3];
    Uint32 slot[4][12];                 /* x, y, 1 / zn, u, v, then the colour words 4 to 7 and the entry's words 13 to 15 */
    Float cx = _nj_screen_.cx, cy = _nj_screen_.cy, xad = _nj_screen_.xad, yad = _nj_screen_.yad;
    Float t, ox, oy, i4, i5, i6, i7, u, v;
    Float *pe, *ce;
    Sint32 i, prev, n;
    Uint32 o = (Uint32)out;

    if (nj_flags & 0x10000)
        return out;
    vx[0].p = a; vx[1].p = b; vx[2].p = c;
    vx[0].u = u0; vx[1].u = u1; vx[2].u = u2;
    vx[0].v = v0; vx[1].v = v1; vx[2].v = v2;
    n = 0;
    prev = 2;
    for (i = 0; i < 3; i++) {
        pe = vx[prev].p;
        ce = vx[i].p;
        if ((!(pe[0] > 1.0f)) != (!(ce[0] > 1.0f))) {
            t = (1.0f + -pe[0]) / (ce[0] - pe[0]);
            ox = CNK_FMAC(t, ce[8] - pe[8], pe[8]);
            oy = CNK_FMAC(t, ce[9] - pe[9], pe[9]);
            slot[n][0] = cnk_bits(CNK_FMAC(ox, xad, cx));
            slot[n][1] = cnk_bits(CNK_FMAC(oy, yad, cy));
            slot[n][2] = cnk_bits(1.0f);
            u = CNK_FMAC(t, vx[i].u - vx[prev].u, vx[prev].u);
            v = CNK_FMAC(t, vx[i].v - vx[prev].v, vx[prev].v);
            slot[n][3] = cnk_bits(u);
            slot[n][4] = cnk_bits(v);
            if (_nj_flat_model_flag_ == 0) {
                i4 = CNK_FMAC(t, ce[4] - pe[4], pe[4]);
                i5 = CNK_FMAC(t, ce[5] - pe[5], pe[5]);
                i6 = CNK_FMAC(t, ce[6] - pe[6], pe[6]);
                i7 = CNK_FMAC(t, ce[7] - pe[7], pe[7]);
                slot[n][5] = cnk_bits(i4 * m0);
                slot[n][6] = cnk_bits(i5 + o0);
                slot[n][7] = cnk_bits(i6 + o1);
                slot[n][8] = cnk_bits(i7 + o2);
                slot[n][9] = cnk_bits(CNK_FMAC(t, ce[13] - pe[13], pe[13]));
                slot[n][10] = cnk_bits(CNK_FMAC(t, ce[14] - pe[14], pe[14]));
                slot[n][11] = cnk_bits(CNK_FMAC(t, ce[15] - pe[15], pe[15]));
            }
            n++;
        }
        if (ce[0] > 1.0f) {
            slot[n][0] = cnk_bits(ce[1]);
            slot[n][1] = cnk_bits(ce[2]);
            slot[n][2] = cnk_bits(ce[3]);
            slot[n][3] = cnk_bits(vx[i].u);
            slot[n][4] = cnk_bits(vx[i].v);
            if (_nj_flat_model_flag_ == 0)
                MNT_COLS_TX(slot[n], ce, m0, o0, o1, o2);
            n++;
        }
        prev = i;
    }
    if (_nj_flat_model_flag_ != 0) {
        MNT_COLS_TX(slot[2], c, m0, o0, o1, o2);
        if (n != 3)
            MNT_COLS_TX(slot[3], c, m0, o0, o1, o2);
    }
    MNT_BLOCK(o, slot[0], 0xE0000000);
    MNT_BLOCK(o, slot[1], 0xE0000000);
    if (n != 3)
        MNT_BLOCK(o, slot[3], 0xE0000000);
    MNT_BLOCK(o, slot[2], 0xF0000000);
    _nj_draw_polygon_ += n;
    return (Uint32 *)o;
}

/* 8C0474A8: njCnkSimpleMultiTextureDiffNearClip(u0, v0, u1, v1, u2, v2, m0, m1, m2, m3, o0, o1, o2, a, b, c, out): as the
   textured one above, the colour words 5 to 7 times m1 to m3 plus o0 to o2 (the game's fmac); m2, m3 and o0 to o2 are the
   caller's stack words. The flat model's slot 2 adds o2, not o1, to its word 7 (as the DiffEnv form's does). */
Uint32 *njCnkSimpleMultiTextureDiffNearClip(Float u0, Float v0, Float u1, Float v1, Float u2, Float v2, Float m0, Float m1,
                                            Float m2, Float m3, Float o0, Float o1, Float o2, Float *a, Float *b, Float *c,
                                            Uint32 *out)
{
    MNC_VX vx[3];
    Uint32 slot[4][12];
    Float cx = _nj_screen_.cx, cy = _nj_screen_.cy, xad = _nj_screen_.xad, yad = _nj_screen_.yad;
    Float t, ox, oy, i4, i5, i6, i7, u, v;
    Float *pe, *ce;
    Sint32 i, prev, n;
    Uint32 o = (Uint32)out;

    if (nj_flags & 0x10000)
        return out;
    vx[0].p = a; vx[1].p = b; vx[2].p = c;
    vx[0].u = u0; vx[1].u = u1; vx[2].u = u2;
    vx[0].v = v0; vx[1].v = v1; vx[2].v = v2;
    n = 0;
    prev = 2;
    for (i = 0; i < 3; i++) {
        pe = vx[prev].p;
        ce = vx[i].p;
        if ((!(pe[0] > 1.0f)) != (!(ce[0] > 1.0f))) {
            t = (1.0f + -pe[0]) / (ce[0] - pe[0]);
            ox = CNK_FMAC(t, ce[8] - pe[8], pe[8]);
            oy = CNK_FMAC(t, ce[9] - pe[9], pe[9]);
            slot[n][0] = cnk_bits(CNK_FMAC(ox, xad, cx));
            slot[n][1] = cnk_bits(CNK_FMAC(oy, yad, cy));
            slot[n][2] = cnk_bits(1.0f);
            u = CNK_FMAC(t, vx[i].u - vx[prev].u, vx[prev].u);
            v = CNK_FMAC(t, vx[i].v - vx[prev].v, vx[prev].v);
            slot[n][3] = cnk_bits(u);
            slot[n][4] = cnk_bits(v);
            if (_nj_flat_model_flag_ == 0) {
                i4 = CNK_FMAC(t, ce[4] - pe[4], pe[4]);
                i5 = CNK_FMAC(t, ce[5] - pe[5], pe[5]);
                i6 = CNK_FMAC(t, ce[6] - pe[6], pe[6]);
                i7 = CNK_FMAC(t, ce[7] - pe[7], pe[7]);
                slot[n][5] = cnk_bits(i4 * m0);
                slot[n][6] = cnk_bits(CNK_FMAC(m1, i5, o0));
                slot[n][7] = cnk_bits(CNK_FMAC(m2, i6, o1));
                slot[n][8] = cnk_bits(CNK_FMAC(m3, i7, o2));
                slot[n][9] = cnk_bits(CNK_FMAC(t, ce[13] - pe[13], pe[13]));
                slot[n][10] = cnk_bits(CNK_FMAC(t, ce[14] - pe[14], pe[14]));
                slot[n][11] = cnk_bits(CNK_FMAC(t, ce[15] - pe[15], pe[15]));
            }
            n++;
        }
        if (ce[0] > 1.0f) {
            slot[n][0] = cnk_bits(ce[1]);
            slot[n][1] = cnk_bits(ce[2]);
            slot[n][2] = cnk_bits(ce[3]);
            slot[n][3] = cnk_bits(vx[i].u);
            slot[n][4] = cnk_bits(vx[i].v);
            if (_nj_flat_model_flag_ == 0)
                MNT_COLS_DF(slot[n], ce, m0, m1, m2, m3, o0, o1, o2);
            n++;
        }
        prev = i;
    }
    if (_nj_flat_model_flag_ != 0) {
        MNT_COLS_DF(slot[2], c, m0, m1, m2, m3, o0, o2, o2);   /* word 7 adds o2 here (the listing reads stack word 0x138) */
        if (n != 3)
            MNT_COLS_DF(slot[3], c, m0, m1, m2, m3, o0, o1, o2);
    }
    MNT_BLOCK(o, slot[0], 0xE0000000);
    MNT_BLOCK(o, slot[1], 0xE0000000);
    if (n != 3)
        MNT_BLOCK(o, slot[3], 0xE0000000);
    MNT_BLOCK(o, slot[2], 0xF0000000);
    _nj_draw_polygon_ += n;
    return (Uint32 *)o;
}

/* 8C048368: njCnkSimpleMultiTextureEnvNearClip(m0, o0, o1, o2, a, b, c, out): the triangle a, b, c cut at the plane, the
   textured vertices' u and v from the entries' normal (words 10 and 11: 0.5 times the word plus the scroll su and sv, the scroll
   being nj_flags bit 17's uv scroll plus 0.5, else 0.5; a cut vertex's normal is interpolated along the edge first), the colour
   words as the plain textured form. Returns the next block. */
Uint32 *njCnkSimpleMultiTextureEnvNearClip(Float m0, Float o0, Float o1, Float o2, Float *a, Float *b, Float *c, Uint32 *out)
{
    Float *e[3];
    Uint32 slot[4][12];
    Float cx = _nj_screen_.cx, cy = _nj_screen_.cy, xad = _nj_screen_.xad, yad = _nj_screen_.yad;
    Float su = 0.5f, sv = 0.5f;
    Float t, ox, oy, i4, i5, i6, i7, i10, i11, u, v;
    Float *pe, *ce;
    Sint32 i, prev, n;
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
    n = 0;
    prev = 2;
    for (i = 0; i < 3; i++) {
        pe = e[prev];
        ce = e[i];
        if ((!(pe[0] > 1.0f)) != (!(ce[0] > 1.0f))) {
            t = (1.0f + -pe[0]) / (ce[0] - pe[0]);
            ox = CNK_FMAC(t, ce[8] - pe[8], pe[8]);
            oy = CNK_FMAC(t, ce[9] - pe[9], pe[9]);
            slot[n][0] = cnk_bits(CNK_FMAC(ox, xad, cx));
            slot[n][1] = cnk_bits(CNK_FMAC(oy, yad, cy));
            slot[n][2] = cnk_bits(1.0f);
            i10 = CNK_FMAC(t, ce[10] - pe[10], pe[10]);
            i11 = CNK_FMAC(t, ce[11] - pe[11], pe[11]);
            u = CNK_FMAC(0.5f, i10, su);
            v = CNK_FMAC(0.5f, i11, sv);
            slot[n][3] = cnk_bits(u);
            slot[n][4] = cnk_bits(v);
            if (_nj_flat_model_flag_ == 0) {
                i4 = CNK_FMAC(t, ce[4] - pe[4], pe[4]);
                i5 = CNK_FMAC(t, ce[5] - pe[5], pe[5]);
                i6 = CNK_FMAC(t, ce[6] - pe[6], pe[6]);
                i7 = CNK_FMAC(t, ce[7] - pe[7], pe[7]);
                slot[n][5] = cnk_bits(i4 * m0);
                slot[n][6] = cnk_bits(i5 + o0);
                slot[n][7] = cnk_bits(i6 + o1);
                slot[n][8] = cnk_bits(i7 + o2);
                slot[n][9] = cnk_bits(CNK_FMAC(t, ce[13] - pe[13], pe[13]));
                slot[n][10] = cnk_bits(CNK_FMAC(t, ce[14] - pe[14], pe[14]));
                slot[n][11] = cnk_bits(CNK_FMAC(t, ce[15] - pe[15], pe[15]));
            }
            n++;
        }
        if (ce[0] > 1.0f) {
            slot[n][0] = cnk_bits(ce[1]);
            slot[n][1] = cnk_bits(ce[2]);
            slot[n][2] = cnk_bits(ce[3]);
            slot[n][3] = cnk_bits(CNK_FMAC(0.5f, ce[10], su));
            slot[n][4] = cnk_bits(CNK_FMAC(0.5f, ce[11], sv));
            if (_nj_flat_model_flag_ == 0)
                MNT_COLS_TX(slot[n], ce, m0, o0, o1, o2);
            n++;
        }
        prev = i;
    }
    if (_nj_flat_model_flag_ != 0) {
        MNT_COLS_TX(slot[2], c, m0, o0, o1, o2);
        if (n != 3)
            MNT_COLS_TX(slot[3], c, m0, o0, o1, o2);
    }
    MNT_BLOCK(o, slot[0], 0xE0000000);
    MNT_BLOCK(o, slot[1], 0xE0000000);
    if (n != 3)
        MNT_BLOCK(o, slot[3], 0xE0000000);
    MNT_BLOCK(o, slot[2], 0xF0000000);
    _nj_draw_polygon_ += n;
    return (Uint32 *)o;
}

/* 8C046F24: njCnkSimpleMultiTextureDiffEnvNearClip(m0, m1, m2, m3, o0, o1, o2, a, b, c, out): the Env form's texture
   coordinates with the Diff form's colour words (word 5 times m1 plus o0, and so on). The flat model's slot 2 adds o2, not o1,
   to its word 6 (the game's listing reads fr10 there): the one place the Diff forms differ. Returns the next block. */
Uint32 *njCnkSimpleMultiTextureDiffEnvNearClip(Float m0, Float m1, Float m2, Float m3, Float o0, Float o1, Float o2, Float *a,
                                               Float *b, Float *c, Uint32 *out)
{
    Float *e[3];
    Uint32 slot[4][12];
    Float cx = _nj_screen_.cx, cy = _nj_screen_.cy, xad = _nj_screen_.xad, yad = _nj_screen_.yad;
    Float su = 0.5f, sv = 0.5f;
    Float t, ox, oy, i4, i5, i6, i7, i10, i11, u, v;
    Float *pe, *ce;
    Sint32 i, prev, n;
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
    n = 0;
    prev = 2;
    for (i = 0; i < 3; i++) {
        pe = e[prev];
        ce = e[i];
        if ((!(pe[0] > 1.0f)) != (!(ce[0] > 1.0f))) {
            t = (1.0f + -pe[0]) / (ce[0] - pe[0]);
            ox = CNK_FMAC(t, ce[8] - pe[8], pe[8]);
            oy = CNK_FMAC(t, ce[9] - pe[9], pe[9]);
            slot[n][0] = cnk_bits(CNK_FMAC(ox, xad, cx));
            slot[n][1] = cnk_bits(CNK_FMAC(oy, yad, cy));
            slot[n][2] = cnk_bits(1.0f);
            i10 = CNK_FMAC(t, ce[10] - pe[10], pe[10]);
            i11 = CNK_FMAC(t, ce[11] - pe[11], pe[11]);
            u = CNK_FMAC(0.5f, i10, su);
            v = CNK_FMAC(0.5f, i11, sv);
            slot[n][3] = cnk_bits(u);
            slot[n][4] = cnk_bits(v);
            if (_nj_flat_model_flag_ == 0) {
                i4 = CNK_FMAC(t, ce[4] - pe[4], pe[4]);
                i5 = CNK_FMAC(t, ce[5] - pe[5], pe[5]);
                i6 = CNK_FMAC(t, ce[6] - pe[6], pe[6]);
                i7 = CNK_FMAC(t, ce[7] - pe[7], pe[7]);
                slot[n][5] = cnk_bits(i4 * m0);
                slot[n][6] = cnk_bits(CNK_FMAC(m1, i5, o0));
                slot[n][7] = cnk_bits(CNK_FMAC(m2, i6, o1));
                slot[n][8] = cnk_bits(CNK_FMAC(m3, i7, o2));
                slot[n][9] = cnk_bits(CNK_FMAC(t, ce[13] - pe[13], pe[13]));
                slot[n][10] = cnk_bits(CNK_FMAC(t, ce[14] - pe[14], pe[14]));
                slot[n][11] = cnk_bits(CNK_FMAC(t, ce[15] - pe[15], pe[15]));
            }
            n++;
        }
        if (ce[0] > 1.0f) {
            slot[n][0] = cnk_bits(ce[1]);
            slot[n][1] = cnk_bits(ce[2]);
            slot[n][2] = cnk_bits(ce[3]);
            slot[n][3] = cnk_bits(CNK_FMAC(0.5f, ce[10], su));
            slot[n][4] = cnk_bits(CNK_FMAC(0.5f, ce[11], sv));
            if (_nj_flat_model_flag_ == 0)
                MNT_COLS_DF(slot[n], ce, m0, m1, m2, m3, o0, o1, o2);
            n++;
        }
        prev = i;
    }
    if (_nj_flat_model_flag_ != 0) {
        MNT_COLS_DF(slot[2], c, m0, m1, m2, m3, o0, o2, o2);
        if (n != 3)
            MNT_COLS_DF(slot[3], c, m0, m1, m2, m3, o0, o1, o2);
    }
    MNT_BLOCK(o, slot[0], 0xE0000000);
    MNT_BLOCK(o, slot[1], 0xE0000000);
    if (n != 3)
        MNT_BLOCK(o, slot[3], 0xE0000000);
    MNT_BLOCK(o, slot[2], 0xF0000000);
    _nj_draw_polygon_ += n;
    return (Uint32 *)o;
}
