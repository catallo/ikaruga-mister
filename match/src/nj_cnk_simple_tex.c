/* nj_cnk_simple_tex.c: the Simple chunk model's textured strips, not clipped (nj_cnk_simple_strip.c's polygon strips with a u and
   a v after each vertex's index: 16-bit, times the scale, 1/256 or 1/1024), on the 32-byte screen vertices of
   nj_cnk_simple.h. The block is: word 0 the header (0xE0000000, or 0xF0000000 for a strip's last), 1 to 3 the entry's x, y and
   1/zn, 4 and 5 u and v, 6 and 7 the entry's fifth and sixth words as they are (the D8 ones: the colour and the
   specular) or, lit, the intensity plus the ambient (at least the ambient) and the specular.
   Texture (8C04DA6C) and Db (8C05183C, two-sided: a back-facing triangle is written too, with the intensity and the
   specular negated) walk the strip as triangles and write the facing ones as njCnkSimplePolygon does (its comment says how);
   D8 (8C04EB20) does so with the plain words; D8Db (8C04EFC8) writes every vertex. The frame's polygon counts (drawn: the
   blocks written; calculated: the strips' vertices) grow. */
#include "sdk.h"
#include "nj_cnk_simple.h"


/* the entry e as a block under header H at store-queue address A with u, v, and words 6 and 7 W6, W7; A moves on */
#define TXBLOCK(A, E, H, U, V, W6, W7) { \
    volatile Uint32 *x_ = SQ_PTR(A); \
    x_[0] = (H); x_[1] = cnk_bits((E)[1]); x_[2] = cnk_bits((E)[2]); x_[3] = cnk_bits((E)[3]); \
    x_[4] = cnk_bits(U); x_[5] = cnk_bits(V); x_[6] = (W6); x_[7] = (W7); \
    SQ_SEND(x_); \
    (A) += 32; \
}

/* the lit words: the intensity (negated when N) plus the ambient, at least the ambient; the specular (negated when N) */
#define TXLIT(A, E, H, U, V, AMB, N) { \
    Float w_ = ((N) ? -(E)[4] : (E)[4]) + (AMB); \
    if ((AMB) > w_) \
        w_ = (AMB); \
    TXBLOCK(A, E, H, U, V, cnk_bits(w_), cnk_bits((N) ? -(E)[5] : (E)[5])); \
}

/* 8C04DA6C: njCnkSimpleTexture(ambient, scale, strips, vbuf, flags, out): the facing triangles of a textured strip chunk,
   lit; returns the next block */
Uint32 *njCnkSimpleTexture(Float ambient, Float scale, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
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
            cross = ((v2[1] - v1[1]) * (v0[2] - v1[2]) - (v2[2] - v1[2]) * (v0[1] - v1[1])) * sign;
            sign = -sign;
            if (0.0f > cross) {
                if (run == 0) {
                    TXLIT(o, v0, 0xE0000000, u0, w0, ambient, 0);
                    run++;
                }
                TXLIT(o, v1, 0xE0000000, u1, w1, ambient, 0);
                run++;
            } else if (run != 0) {
                run++;
                TXLIT(o, v1, 0xF0000000, u1, w1, ambient, 0);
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
            TXLIT(o, v2, 0xF0000000, u2, w2, ambient, 0);
            draw += run + 1;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}

/* 8C04EB20: njCnkSimpleTextureD8(scale, strips, vbuf, flags, out): as Texture, with the entries' fifth and sixth words as
   they are (a colour) */
Uint32 *njCnkSimpleTextureD8(Float scale, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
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
            cross = ((v2[1] - v1[1]) * (v0[2] - v1[2]) - (v2[2] - v1[2]) * (v0[1] - v1[1])) * sign;
            sign = -sign;
            if (0.0f > cross) {
                if (run == 0) {
                    TXBLOCK(o, v0, 0xE0000000, u0, w0, ((Uint32 *)v0)[4], ((Uint32 *)v0)[5]);
                    run++;
                }
                TXBLOCK(o, v1, 0xE0000000, u1, w1, ((Uint32 *)v1)[4], ((Uint32 *)v1)[5]);
                run++;
            } else if (run != 0) {
                run++;
                TXBLOCK(o, v1, 0xF0000000, u1, w1, ((Uint32 *)v1)[4], ((Uint32 *)v1)[5]);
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
            TXBLOCK(o, v2, 0xF0000000, u2, w2, ((Uint32 *)v2)[4], ((Uint32 *)v2)[5]);
            draw += run + 1;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}

/* 8C04EFC8: njCnkSimpleTextureD8Db(scale, strips, vbuf, flags, out): every vertex of the strips (no facing test), the
   entries' fifth and sixth words as they are */
Uint32 *njCnkSimpleTextureD8Db(Float scale, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 total = 0;
    Sint32 n, k;
    Float *e;
    Float u, w;

    do {
        n = *p++;
        if (n < 0)
            n = -n;
        total += n;
        for (k = 0; k < n; k++) {
            e = vbuf + (*p++) * 8;
            u = (Float)(*p++) * scale;
            w = (Float)(*p++) * scale;
            if (k >= 2)
                p += skip;
            TXBLOCK(o, e, (k == n - 1) ? 0xF0000000 : 0xE0000000, u, w, ((Uint32 *)e)[4], ((Uint32 *)e)[5]);
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += total;
    _nj_calc_polygon_ += total;
    return (Uint32 *)o;
}

/* 8C05183C: njCnkSimpleTextureDb(ambient, scale, strips, vbuf, flags, out): as Texture, two-sided: a back-facing
   triangle runs a strip of its own, with the intensity and the specular negated */
Uint32 *njCnkSimpleTextureDb(Float ambient, Float scale, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 draw = 0, calc = 0;
    Sint32 n, front, back;
    Float *v0, *v1, *v2;
    Float u0, w0, u1, w1, u2, w2;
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
        calc += n;
        n -= 2;
        front = 0;
        back = 0;
        u0 = (Float)(*p++) * scale;
        w0 = (Float)(*p++) * scale;
        v1 = vbuf + (*p++) * 8;
        u1 = (Float)(*p++) * scale;
        w1 = (Float)(*p++) * scale;
        do {
            v2 = vbuf + (*p++) * 8;
            u2 = (Float)(*p++) * scale;
            w2 = (Float)(*p++) * scale;
            cross = ((v2[1] - v1[1]) * (v0[2] - v1[2]) - (v2[2] - v1[2]) * (v0[1] - v1[1])) * sign;
            sign = -sign;
            if (0.0f > cross) {
                if (back != 0) {
                    back++;
                    TXLIT(o, v1, 0xF0000000, u1, w1, ambient, 1);
                    draw += back;
                    back = 0;
                }
                if (front == 0) {
                    TXLIT(o, v0, 0xE0000000, u0, w0, ambient, 0);
                    front++;
                }
                TXLIT(o, v1, 0xE0000000, u1, w1, ambient, 0);
                front++;
            } else {
                if (front != 0) {
                    front++;
                    TXLIT(o, v1, 0xF0000000, u1, w1, ambient, 0);
                    draw += front;
                    front = 0;
                }
                if (back == 0) {
                    TXLIT(o, v0, 0xE0000000, u0, w0, ambient, 1);
                    back++;
                }
                TXLIT(o, v1, 0xE0000000, u1, w1, ambient, 1);
                back++;
            }
            p += skip;
            v0 = v1;
            v1 = v2;
            n--;
            u0 = u1; w0 = w1;
            u1 = u2; w1 = w2;
        } while (n != 0);
        if (front != 0) {
            TXLIT(o, v2, 0xF0000000, u2, w2, ambient, 0);
            draw += front + 1;
        } else if (back != 0) {
            TXLIT(o, v2, 0xF0000000, u2, w2, ambient, 1);
            draw += back + 1;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}
