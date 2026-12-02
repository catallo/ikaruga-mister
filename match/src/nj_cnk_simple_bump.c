/* nj_cnk_simple_bump.c: the Simple chunk model's bump-mapped texture strips (njCnkSimpleTextureBump, not clipped, and
   njCnkSimpleTextureBumpClip, with the near clip njCnkSimpleTextureBumpNearClip). They walk the strips as
   nj_cnk_simple_tex.c's Texture does (the facing triangles, the same blocks, the first and the last with their headers),
   but every block's words 6 and 7 are the bump's light words: the colour word _nj_cnk_simple_bump_lt_color_ and the word
   FUN_8c043ba0 makes of the light's unit direction in the bump's frame (BUMP_LIGHT below). The ambient is not used. */
#include "sdk.h"
#include "nj_cnk_simple.h"
#include "nj_cnk_simple_txm.h"

extern Uint32 _nj_cnk_simple_bump_lt_color_;   /* 8C0DA494: the bump's colour word (block word 6) */
extern Uint32 FUN_8c043ba0(Float *v);          /* 8C043BA0: the light word of a unit direction (word 7) */
extern Float nj_cnk_simple_bump_f[6];          /* 8C11F020: the bump's six words (over 32767) */

/* the bump light: M (16 floats) is the bump's frame, row 0 the cross product of (f0 f1 f2) and (f3 f4 f5) with a 0, row 1
   (-f0 -f1 -f2) with a 0, row 2 (f3 f4 f5) with a 0, row 3 (0 0 0 1); njMultiMatrix(M, the XMTRX) makes it the frame in view
   space; V (3 floats) is the three rows dotted with the Simple light (each a fused product-sum, as the game's fmac: its
   x and z terms fused on the y term), normalised; lt is the colour word, fn the light word of V. */
#define BUMP_LIGHT(M, V, XF, LT, FN) { \
    Float *f_ = nj_cnk_simple_bump_f; \
    Float *l_ = &nj_cnk_simple_light.x; \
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
    (LT) = _nj_cnk_simple_bump_lt_color_; \
    (FN) = FUN_8c043ba0(V); \
}

/* 8C04DC64: njCnkSimpleTextureBump(ambient, scale, strips, vbuf, flags, out): the facing triangles of the bump-mapped
   textured strips, with the bump light's two words (see BUMP_LIGHT); returns the next block */
Uint32 *njCnkSimpleTextureBump(Float ambient, Float scale, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 draw = 0, calc = 0;
    Sint32 n, run;
    Float *v0, *v1, *v2;
    Float u0, w0, u1, w1, u2, w2;
    Float sign, cross;
    Uint32 fl = nj_flags;
    Float m[16], lv[3];
    Uint32 lt, fn;
    CNK_XF_DECL

    CNK_XF_GET();
    BUMP_LIGHT(m, lv, cnk_xf_, lt, fn);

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
        run = 0;
        u0 = (Float)(*p++) * scale;
        w0 = (Float)(*p++) * scale;
        v1 = vbuf + (*p++) * 8;
        u1 = (Float)(*p++) * scale;
        w1 = (Float)(*p++) * scale;
        do {
            v2 = vbuf + (*p++) * 8;
            u2 = (Float)(*p++) * scale;
            w2 = (Float)(*p++) * scale;
            cross = ((v0[2] - v1[2]) * (v2[1] - v1[1]) - (v0[1] - v1[1]) * (v2[2] - v1[2])) * sign;
            sign = -sign;
            if (0.0f > cross) {
                if (run == 0) {
                    TXBLOCK(o, v0, 0xE0000000, u0, w0, lt, fn);
                    run++;
                }
                TXBLOCK(o, v1, 0xE0000000, u1, w1, lt, fn);
                run++;
            } else if (run != 0) {
                run++;
                TXBLOCK(o, v1, 0xF0000000, u1, w1, lt, fn);
                draw += run;
                run = 0;
            }
            p += skip;
            v0 = v1;
            v1 = v2;
            n--;
            u0 = u1; w0 = w1;
            u1 = u2; w1 = w2;
        } while (n != 0);
        if (run != 0) {
            TXBLOCK(o, v2, 0xF0000000, u2, w2, lt, fn);
            draw += run + 1;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}

/* the clipped form's light words, kept in the game's variables (the near clip reads them too): the light word (block word
   7) and the colour word (block word 6) */
Uint32 nj_cnk_simple_bump_fn;                  /* 8C11EAC0 */
Uint32 nj_cnk_simple_bump_lt;                  /* 8C11EAC4 */

/* 8C04E514: njCnkSimpleTextureBumpNearClip, the near clip of a triangle with a vertex behind the plane (the blocks it writes
   are the cut triangle's; returns the next block) */
Uint32 *njCnkSimpleTextureBumpNearClip(Float u0, Float w0, Float u1, Float w1, Float u2, Float w2, Float ambient, Float sign,
                                       Float *a, Float *b, Float *c, Uint32 *out);

/* 8C04E02C: njCnkSimpleTextureBumpClip(ambient, scale, strips, vbuf, flags, out): njCnkSimpleTextureBump with the near clip.
   A triangle with a vertex whose zn is not over 1.0 is not facing as far as the strip goes (its cross product counts as 1.0):
   it ends the strip being written. When some vertex's zn is over 1.0 and some is not, the triangle is cut by
   njCnkSimpleTextureBumpNearClip, which writes its blocks and returns the next one. */
Uint32 *njCnkSimpleTextureBumpClip(Float ambient, Float scale, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 draw = 0, calc = 0;
    Sint32 n, run, near;
    Float *v0, *v1, *v2;
    Float u0, w0, u1, w1, u2, w2;
    Float sign, cross;
    Uint32 fl = nj_flags;
    Float m[16], lv[3];
    CNK_XF_DECL

    CNK_XF_GET();
    BUMP_LIGHT(m, lv, cnk_xf_, nj_cnk_simple_bump_lt, nj_cnk_simple_bump_fn);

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
        run = 0;
        u0 = (Float)(*p++) * scale;
        w0 = (Float)(*p++) * scale;
        v1 = vbuf + (*p++) * 8;
        u1 = (Float)(*p++) * scale;
        w1 = (Float)(*p++) * scale;
        do {
            v2 = vbuf + (*p++) * 8;
            u2 = (Float)(*p++) * scale;
            w2 = (Float)(*p++) * scale;
            near = 1;
            if (v0[0] > 1.0f && v1[0] > 1.0f && v2[0] > 1.0f) {
                near = 0;
                cross = ((v0[2] - v1[2]) * (v2[1] - v1[1]) - (v0[1] - v1[1]) * (v2[2] - v1[2])) * sign;
            } else {
                cross = 1.0f;
            }
            if (0.0f > cross) {
                if (run == 0) {
                    TXBLOCK(o, v0, 0xE0000000, u0, w0, nj_cnk_simple_bump_lt, nj_cnk_simple_bump_fn);
                    run++;
                }
                TXBLOCK(o, v1, 0xE0000000, u1, w1, nj_cnk_simple_bump_lt, nj_cnk_simple_bump_fn);
                run++;
            } else if (run != 0) {
                run++;
                TXBLOCK(o, v1, 0xF0000000, u1, w1, nj_cnk_simple_bump_lt, nj_cnk_simple_bump_fn);
                draw += run;
                run = 0;
            }
            if (near && (v0[0] > 1.0f || v1[0] > 1.0f || v2[0] > 1.0f))
                o = (Uint32)njCnkSimpleTextureBumpNearClip(u0, w0, u1, w1, u2, w2, ambient, sign, v0, v1, v2, (Uint32 *)o);
            p += skip;
            sign = -sign;
            v0 = v1;
            v1 = v2;
            n--;
            u0 = u1; w0 = w1;
            u1 = u2; w1 = w2;
        } while (n != 0);
        if (run != 0) {
            TXBLOCK(o, v2, 0xF0000000, u2, w2, nj_cnk_simple_bump_lt, nj_cnk_simple_bump_fn);
            draw += run + 1;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}
