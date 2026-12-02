/* nj_cnk_easy_bump.c: the Easy chunk model's bump-mapped texture strips: njCnkEasyTextureBump (not clipped) and
   njCnkEasyTextureBumpClip (with the near clip, njCnkEasyTextureBumpNearClip, which is the game's own). The strips are
   those of njCnkEasyTexture (nj_cnk_strip.c): a vertex count (negative for the other winding: its absolute value counts),
   then each vertex's index into the screen-vertex buffer (16 bytes: x, y, 1/zn and a fourth word, not used here), its u and
   its v (16-bit, times scale), and after the third vertex the chunk's user words. Each vertex is a 32-byte block through the
   store queue: word 0 the header (0xE0000000, 0xF0000000 for the strip's last vertex), 1 to 3 x, y, 1/zn, 4 and 5 u and v,
   6 the colour word _nj_cnk_easy_bump_lt_color_ and 7 the bump light's word (BUMP_LIGHT below): the same two for every block
   of the call. The frame's polygon counts (drawn and calculated) grow by the vertices (calc) and the blocks (draw).
   The clip version writes a run of triangles (prev, cur, next) while all three are strictly in front (0 < 1/zn < 1: a
   vertex at 1/zn 1.0 or NaN is not); a triangle that is not ends the run (its last vertex with the end header), and when
   some vertex is strictly in front the triangle is cut by the near clip. The two words are kept in nj_cnk_bump_lt and
   nj_cnk_bump_col for the near clip to read. Returns the next block. */
#include "sdk.h"
#include "nj_cnk.h"

extern Float nj_cnk_bump_f[6];                  /* 8C11F008: a bump texture's six words (nj_cnk_plist.c) */
extern Uint32 _nj_cnk_easy_bump_lt_color_;      /* 8C0DA490: the bump's colour word (SDK) */
extern Uint32 FUN_8c03d7d8(Float *v);           /* 8C03D7D8: the light word of a unit direction in the bump's frame */
Uint32 *njCnkEasyTextureBumpNearClip(Float u0, Float v0, Float u1, Float v1, Float u2, Float v2, Float *a, Float *b,
                                     Float *c, Uint32 *out);

Uint32 nj_cnk_bump_col;                         /* 8C11EA6C: the light word of the last Clip (block word 7) */
Uint32 nj_cnk_bump_lt;                          /* 8C11EA70: the colour word of the last Clip (block word 6) */

#define IN_BUMP(Z) ((Z) > 0.0f && 1.0f > (Z))

/* the bump light: M (16 floats) is the bump's frame, row 0 the cross product of (f0 f1 f2) and (f3 f4 f5) with a 0, row 1
   (-f0 -f1 -f2) with a 0, row 2 (f3 f4 f5) with a 0, row 3 (0 0 0 1); njMultiMatrix(M, the XMTRX) makes it the frame in view
   space; V (3 floats) is the three rows dotted with the light (each a fused product-sum, as the game's fmac: its x and z terms
   fused on the y term), normalised; LT is the colour word and FN the light word of V. */
#define BUMP_LIGHT(M, V, XF, LT, FN) { \
    Float *f_ = nj_cnk_bump_f; \
    Float *l_ = &nj_cnk_easy_light.x; \
    (M)[0] = f_[1] * f_[5] - f_[2] * f_[4]; \
    (M)[1] = f_[2] * f_[3] - f_[5] * f_[0]; \
    (M)[2] = f_[4] * f_[0] - f_[1] * f_[3]; \
    (M)[3] = 0.0f; \
    (M)[4] = -f_[0]; \
    (M)[5] = -f_[1]; \
    (M)[6] = -f_[2]; \
    (M)[7] = 0.0f; \
    (M)[8] = f_[3]; \
    (M)[9] = f_[4]; \
    (M)[10] = f_[5]; \
    (M)[11] = 0.0f; \
    (M)[12] = 0.0f; \
    (M)[13] = 0.0f; \
    (M)[14] = 0.0f; \
    (M)[15] = 1.0f; \
    njMultiMatrix((NJS_MATRIX *)(M), (const NJS_MATRIX *)(XF)); \
    (V)[0] = CNK_FMAC(l_[2], (M)[2], CNK_FMAC(l_[0], (M)[0], (M)[1] * l_[1])); \
    (V)[1] = CNK_FMAC(l_[2], (M)[6], CNK_FMAC(l_[0], (M)[4], (M)[5] * l_[1])); \
    (V)[2] = CNK_FMAC(l_[2], (M)[10], CNK_FMAC(l_[0], (M)[8], (M)[9] * l_[1])); \
    njUnitVector((NJS_VECTOR *)(V)); \
    (LT) = _nj_cnk_easy_bump_lt_color_; \
    (FN) = FUN_8c03d7d8(V); \
}

/* 8C03FF74: njCnkEasyTextureBump(scale, strips, vbuf, flags, out): the strips of a bump-mapped textured strip chunk, not
   clipped (see the top of this file); returns the next block */
Uint32 *njCnkEasyTextureBump(Float scale, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 total = 0;
    Sint32 n, k;
    Uint32 *e;
    Float u, v;
    Uint32 lt, fn;
    Float m[16], lv[3];
    volatile Uint32 *x;
    CNK_XF_DECL

    CNK_XF_GET();
    BUMP_LIGHT(m, lv, cnk_xf_, lt, fn);
    do {
        n = *p++;
        if (n < 0)
            n = -n;
        total += n;
        for (k = 0; k < n; k++) {
            e = (Uint32 *)(vbuf + (*p++) * 4);
            u = (Float)(*p++) * scale;
            v = (Float)(*p++) * scale;
            if (k >= 2)
                p += skip;
            x = (volatile Uint32 *)SQ_PTR(o);
            x[7] = fn;
            x[6] = lt;
            x[5] = cnk_bits(v);
            x[4] = cnk_bits(u);
            x[3] = e[2];
            x[2] = e[1];
            x[1] = e[0];
            x[0] = (k == n - 1) ? 0xF0000000 : 0xE0000000;
            SQ_SEND(x);
            o += 32;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += total;
    _nj_calc_polygon_ += total;
    return (Uint32 *)o;
}

/* the block of the entry E (16 bytes) with u, v (U, V), the header H and the two light words, at store-queue address A;
   A moves on by the block's 32 bytes */
#define BBLOCK(A, E, U, V, H, LT, FN) { \
    volatile Uint32 *x_ = (volatile Uint32 *)SQ_PTR(A); \
    x_[7] = (FN); x_[6] = (LT); \
    x_[5] = cnk_bits(V); x_[4] = cnk_bits(U); \
    x_[3] = ((Uint32 *)(E))[2]; x_[2] = ((Uint32 *)(E))[1]; x_[1] = ((Uint32 *)(E))[0]; \
    x_[0] = (H); \
    SQ_SEND(x_); \
    (A) += 32; \
}

/* 8C040288: njCnkEasyTextureBumpClip(scale, strips, vbuf, flags, out): as njCnkEasyTextureBump, with the near clip: a
   triangle with a vertex not strictly in front ends the run of blocks, and one with a vertex strictly in front is cut by
   njCnkEasyTextureBumpNearClip (the three vertices' u and v with it). The counts: the blocks (draw) and the strip vertices
   (calc). */
Uint32 *njCnkEasyTextureBumpClip(Float scale, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 draw = 0, calc = 0;
    Sint32 n, k, run;
    Float *prev, *cur, *next;
    Float up, vp, uc, vc, un, vn;
    Float zp, zc, zn;
    Uint32 lt, fn;
    Float m[16], lv[3];
    CNK_XF_DECL

    CNK_XF_GET();
    BUMP_LIGHT(m, lv, cnk_xf_, lt, fn);
    nj_cnk_bump_lt = lt;
    nj_cnk_bump_col = fn;
    do {
        n = *p++;
        if (n < 0)
            n = -n;
        calc += n;
        run = 0;
        prev = vbuf + (*p++) * 4;
        up = (Float)(*p++) * scale;
        vp = (Float)(*p++) * scale;
        cur = vbuf + (*p++) * 4;
        uc = (Float)(*p++) * scale;
        vc = (Float)(*p++) * scale;
        zp = prev[2];
        zc = cur[2];
        k = n - 2;
        do {
            next = vbuf + (*p++) * 4;
            un = (Float)(*p++) * scale;
            vn = (Float)(*p++) * scale;
            zn = next[2];
            if (IN_BUMP(zp) && IN_BUMP(zc) && IN_BUMP(zn)) {
                if (run == 0) {
                    BBLOCK(o, prev, up, vp, 0xE0000000, lt, fn);
                    run++;
                }
                BBLOCK(o, cur, uc, vc, 0xE0000000, lt, fn);
                run++;
            } else {
                if (run != 0) {
                    BBLOCK(o, cur, uc, vc, 0xF0000000, lt, fn);
                    draw += run + 1;
                    run = 0;
                }
                if (IN_BUMP(zp) || IN_BUMP(zc) || IN_BUMP(zn))
                    o = (Uint32)njCnkEasyTextureBumpNearClip(up, vp, uc, vc, un, vn, prev, cur, next, (Uint32 *)o);
            }
            p += skip;
            zp = zc;
            zc = zn;
            prev = cur;
            cur = next;
            up = uc;
            vp = vc;
            uc = un;
            vc = vn;
            k--;
        } while (k != 0);
        if (run != 0) {
            BBLOCK(o, cur, uc, vc, 0xF0000000, lt, fn);
            draw += run + 1;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}
