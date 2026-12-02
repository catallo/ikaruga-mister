/* nj_cnk_simple_texclip.c: the Simple chunk model's textured strips when some vertex may be behind the near plane
   (nj_cnk_simple_tex.c's with the near clip; nj_cnk_texclip.c's Easy ones are the siblings). A triangle with a vertex whose zn
   (word 0 of the entry) is not over 1.0 ("near": the tests are 1.0 > zn in Texture and Db, not (zn > 1.0) in the D8 ones) is
   not written as it is: it ends the strip being written (with the vertex it still owes under the end header) and, when some
   vertex has zn over 1.0, is cut by the NearClip routine (nj_cnk_simple_texnear.c), which writes its blocks and returns the
   next. Otherwise as the unclipped routines. */
#include "sdk.h"
#include "nj_cnk_simple_txm.h"
#include "nj_cnk_simple_tx.h"

/* 8C04E89C: njCnkSimpleTextureClip(ambient, scale, strips, vbuf, flags, out): as njCnkSimpleTexture, with the near clip */
Uint32 *njCnkSimpleTextureClip(Float ambient, Float scale, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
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
            if (!(1.0f > v0[0]) && !(1.0f > v1[0]) && !(1.0f > v2[0])) {
                near = 0;
                cross = ((v2[1] - v1[1]) * (v0[2] - v1[2]) - (v2[2] - v1[2]) * (v0[1] - v1[1])) * sign;
                if (0.0f > cross) {
                    if (run == 0) {
                        TXLIT(o, v0, 0xE0000000, u0, w0, ambient, 0);
                        run++;
                    }
                    TXLIT(o, v1, 0xE0000000, u1, w1, ambient, 0);
                    run++;
                    goto walked;
                }
            }
            if (run != 0) {
                run++;
                TXLIT(o, v1, 0xF0000000, u1, w1, ambient, 0);
                draw += run;
                run = 0;
            }
            if (near && (v0[0] > 1.0f || v1[0] > 1.0f || v2[0] > 1.0f))
                o = (Uint32)njCnkSimpleTextureNearClip(u0, w0, u1, w1, u2, w2, ambient, sign, v0, v1, v2, (Uint32 *)o);
walked:
            sign = -sign;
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

/* 8C04ECE0: njCnkSimpleTextureD8Clip(scale, strips, vbuf, flags, out): as njCnkSimpleTextureD8, with the near clip */
Uint32 *njCnkSimpleTextureD8Clip(Float scale, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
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
            near = 0;
            if (!(v0[0] > 1.0f) || !(v1[0] > 1.0f) || !(v2[0] > 1.0f)) {
                near = 1;
                cross = 1.0f;
            } else {
                cross = ((v1[1] - v0[1]) * (v2[2] - v1[2]) - (v1[2] - v0[2]) * (v2[1] - v1[1])) * sign;
            }
            if (0.0f > cross) {
                if (run == 0) {
                    TXBLOCK(o, v0, 0xE0000000, u0, w0, ((Uint32 *)v0)[4], ((Uint32 *)v0)[5]);
                    run++;
                }
                TXBLOCK(o, v1, 0xE0000000, u1, w1, ((Uint32 *)v1)[4], ((Uint32 *)v1)[5]);
                run++;
            } else if (run != 0) {
                TXBLOCK(o, v1, 0xF0000000, u1, w1, ((Uint32 *)v1)[4], ((Uint32 *)v1)[5]);
                run++;
                draw += run;
                run = 0;
            }
            if (near && (v0[0] > 1.0f || v1[0] > 1.0f || v2[0] > 1.0f))
                o = (Uint32)njCnkSimpleTextureD8NearClip(u0, w0, u1, w1, u2, w2, sign, v0, v1, v2, (Uint32 *)o);
            p += skip;
            sign = -sign;
            v0 = v1;
            v1 = v2;
            n--;
            u0 = u1; w0 = w1;
            u1 = u2; w1 = w2;
        } while (n != 0);
        if (run != 0) {
            TXBLOCK(o, v2, 0xF0000000, u2, w2, ((Uint32 *)v2)[4], ((Uint32 *)v2)[5]);
            run++;
            draw += run;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}

/* 8C04F114: njCnkSimpleTextureD8DbClip(scale, strips, vbuf, flags, out): as njCnkSimpleTextureD8Db (no facing test), with the
   near clip: a strip is walked as triangles, and a near triangle ends it */
Uint32 *njCnkSimpleTextureD8DbClip(Float scale, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
{
    Sint32 nstrips = flags & 0x3FFF;
    Sint32 skip = ((Uint32)flags >> 14) & 3;
    Uint32 o = (Uint32)out;
    Sint32 draw = 0, calc = 0;
    Sint32 n, run, near;
    Float *v0, *v1, *v2;
    Float u0, w0, u1, w1, u2, w2;

    do {
        n = *p++;
        v0 = vbuf + (*p++) * 8;
        if (n < 0)
            n = -n;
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
            near = 0;
            if (!(v0[0] > 1.0f) || !(v1[0] > 1.0f) || !(v2[0] > 1.0f))
                near = 1;
            if (!near) {
                if (run == 0) {
                    TXBLOCK(o, v0, 0xE0000000, u0, w0, ((Uint32 *)v0)[4], ((Uint32 *)v0)[5]);
                    run++;
                }
                TXBLOCK(o, v1, 0xE0000000, u1, w1, ((Uint32 *)v1)[4], ((Uint32 *)v1)[5]);
                run++;
            } else if (run != 0) {
                TXBLOCK(o, v1, 0xF0000000, u1, w1, ((Uint32 *)v1)[4], ((Uint32 *)v1)[5]);
                run++;
                draw += run;
                run = 0;
            }
            if (near && (v0[0] > 1.0f || v1[0] > 1.0f || v2[0] > 1.0f))
                o = (Uint32)njCnkSimpleTextureD8DbNearClip(u0, w0, u1, w1, u2, w2, v0, v1, v2, (Uint32 *)o);
            p += skip;
            v0 = v1;
            v1 = v2;
            n--;
            u0 = u1; w0 = w1;
            u1 = u2; w1 = w2;
        } while (n != 0);
        if (run != 0) {
            TXBLOCK(o, v2, 0xF0000000, u2, w2, ((Uint32 *)v2)[4], ((Uint32 *)v2)[5]);
            run++;
            draw += run;
        }
        nstrips--;
    } while (nstrips != 0);
    _nj_draw_polygon_ += draw;
    _nj_calc_polygon_ += calc;
    return (Uint32 *)o;
}

/* 8C051B0C: njCnkSimpleTextureDbClip(ambient, scale, strips, vbuf, flags, out): as njCnkSimpleTextureDb, with the near clip:
   a near triangle ends the strip being written, front or back */
Uint32 *njCnkSimpleTextureDbClip(Float ambient, Float scale, Sint16 *p, Float *vbuf, Sint32 flags, Uint32 *out)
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
            if (1.0f > v0[0] || 1.0f > v1[0] || 1.0f > v2[0]) {
                if (front != 0) {
                    front++;
                    TXLIT(o, v1, 0xF0000000, u1, w1, ambient, 0);
                    draw += front;
                } else if (back != 0) {
                    back++;
                    TXLIT(o, v1, 0xF0000000, u1, w1, ambient, 1);
                    draw += back;
                }
                front = 0;
                back = 0;
                if (v0[0] > 1.0f || v1[0] > 1.0f || !(1.0f > v2[0]))
                    o = (Uint32)njCnkSimpleTextureDbNearClip(u0, w0, u1, w1, u2, w2, ambient, sign, v0, v1, v2,
                                                             (Uint32 *)o);
            } else {
                cross = ((v2[1] - v1[1]) * (v0[2] - v1[2]) - (v2[2] - v1[2]) * (v0[1] - v1[1])) * sign;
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
            }
            sign = -sign;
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
