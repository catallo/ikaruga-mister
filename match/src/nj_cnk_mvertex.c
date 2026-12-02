/* nj_cnk_mvertex.c: the multi-light Easy chunk model's vertex lists: each chunk's vertices (a position, a normal, and for
   VND8 a diffuse colour word) through the current matrix (XMTRX) to screen vertices of 32 bytes, each sent as its block is
   written: 0 the view depth zn (minus the view z), 1 and 2 the screen x and y (the game's fmac: 1 / zn * (scale * view
   position) + centre), 3 1 / zn, 4 the alpha (1.0; VND8: the colour's alpha over 128; the DepthQueue ones times the depth
   queue's fade), 5 to 7 the colour the lights make (nj_cnk_multi.h's CNK_MLIGHT; VND8: times the diffuse's bytes over
   128). Each routine returns how many vertices are nearer than 1.0 (zn below 1: the near clip's candidates). The routines
   get the list's state (count, vertices, the buffer, its store-queue address) and the screen's xad, yad, cx, cy. The game
   also prefetches the source (pref) and invalidates the buffer's cache lines (ocbi): neither changes what is stored. */
#include "sdk.h"
#include "nj_cnk_multi.h"

NJ_CNK_DQ nj_cnk_dq;                        /* 8C11EFA8 */

/* the 32-byte block at store-queue address A: the eight words, sent */
#define MV_BLOCK(A, W0, W1, W2, W3, W4, W5, W6, W7) { \
    volatile Uint32 *q_ = (volatile Uint32 *)SQ_PTR(A); \
    q_[0] = (W0); q_[1] = (W1); q_[2] = (W2); q_[3] = (W3); q_[4] = (W4); q_[5] = (W5); q_[6] = (W6); q_[7] = (W7); \
    SQ_SEND(q_); \
}

/* The routines read fr7 (the callers leave it as it was, so the C takes four floats, none used): the first direction light's
   dot product of the light with the normal has fr7 times the normal's fourth word, which is 0; fr7 only matters if it is
   not finite.
   8C03ED0C: njCnkEasyMultiVertexVN(f4, f5, f6, f7, list, screen): vertices of x y z nx ny nz */
Sint32 njCnkEasyMultiVertexVN(Float f4, Float f5, Float f6, Float f7, NJ_CNK_VLIST *list, Float *screen)
{
    Sint32 n = list->count;
    Float *src = list->src;
    Uint32 a = (Uint32)list->dst;
    Sint32 near = 0;
    Float v[4], nv[4], c[3];
    Float zn, ooz;
    CNK_XF_DECL

    CNK_XF_GET();
    do {
        v[0] = src[0];
        v[1] = src[1];
        v[2] = src[2];
        v[3] = 1.0f;
        CNK_FTRV(v, v);
        nv[0] = src[3];
        nv[1] = src[4];
        nv[2] = src[5];
        nv[3] = 0.0f;
        CNK_FTRV(nv, nv);
        nv[3] = 0.0f;
        CNK_MLIGHT(v, nv, c);
        zn = -v[2];
        ooz = 1.0f / zn;
        if (1.0f > zn)
            near++;
        MV_BLOCK(a, cnk_bits(zn), cnk_bits(CNK_FMAC(ooz, screen[0] * v[0], screen[2])),
                 cnk_bits(CNK_FMAC(ooz, screen[1] * v[1], screen[3])), cnk_bits(ooz), cnk_bits(1.0f), cnk_bits(c[0]),
                 cnk_bits(c[1]), cnk_bits(c[2]));
        src += 6;
        a += 32;
        n--;
    } while (n != 0);
    return near;
}

/* 8C03EE38: njCnkEasyMultiVertexVND8(list, screen): vertices of x y z nx ny nz and a diffuse colour word (b, g, r, a from
   the low byte up), whose channels over 128 scale the lights' colour and make the alpha */
Sint32 njCnkEasyMultiVertexVND8(Float f4, Float f5, Float f6, Float f7, NJ_CNK_VLIST *list, Float *screen)
{
    Sint32 n = list->count;
    Float *src = list->src;
    Uint32 a = (Uint32)list->dst;
    Sint32 near = 0;
    Float v[4], nv[4], c[3];
    Float zn, ooz, k;
    Uint32 d;
    CNK_XF_DECL

    CNK_XF_GET();
    k = 0.0078125f;
    do {
        v[0] = src[0];
        v[1] = src[1];
        v[2] = src[2];
        v[3] = 1.0f;
        CNK_FTRV(v, v);
        nv[0] = src[3];
        nv[1] = src[4];
        nv[2] = src[5];
        nv[3] = 0.0f;
        CNK_FTRV(nv, nv);
        nv[3] = 0.0f;
        CNK_MLIGHT(v, nv, c);
        d = ((Uint32 *)src)[6];
        zn = -v[2];
        ooz = 1.0f / zn;
        if (1.0f > zn)
            near++;
        c[2] = c[2] * ((Float)(Sint32)(d & 0xFF) * k);
        c[1] = c[1] * ((Float)(Sint32)((d >> 8) & 0xFF) * k);
        c[0] = c[0] * ((Float)(Sint32)((d >> 16) & 0xFF) * k);
        MV_BLOCK(a, cnk_bits(zn), cnk_bits(CNK_FMAC(ooz, screen[0] * v[0], screen[2])),
                 cnk_bits(CNK_FMAC(ooz, screen[1] * v[1], screen[3])), cnk_bits(ooz),
                 cnk_bits((Float)(Sint32)(d >> 24) * k), cnk_bits(c[0]), cnk_bits(c[1]), cnk_bits(c[2]));
        src += 7;
        a += 32;
        n--;
    } while (n != 0);
    return near;
}

/* 8C03F140: njCnkEasyMultiVertexVNDepthQueue(list, screen): VN with the depth queue's fade as the alpha */
Sint32 njCnkEasyMultiVertexVNDepthQueue(Float f4, Float f5, Float f6, Float f7, NJ_CNK_VLIST *list, Float *screen)
{
    Sint32 n = list->count;
    Float *src = list->src;
    Uint32 a = (Uint32)list->dst;
    Sint32 near = 0;
    Float v[4], nv[4], c[3];
    Float zn, ooz, fade;
    CNK_XF_DECL

    CNK_XF_GET();
    do {
        v[0] = src[0];
        v[1] = src[1];
        v[2] = src[2];
        v[3] = 1.0f;
        CNK_FTRV(v, v);
        nv[0] = src[3];
        nv[1] = src[4];
        nv[2] = src[5];
        nv[3] = 0.0f;
        CNK_FTRV(nv, nv);
        nv[3] = 0.0f;
        CNK_MLIGHT(v, nv, c);
        zn = -v[2];
        CNK_DQ_FADE(zn, fade);
        ooz = 1.0f / zn;
        if (1.0f > zn)
            near++;
        MV_BLOCK(a, cnk_bits(zn), cnk_bits(CNK_FMAC(ooz, screen[0] * v[0], screen[2])),
                 cnk_bits(CNK_FMAC(ooz, screen[1] * v[1], screen[3])), cnk_bits(ooz), cnk_bits(fade), cnk_bits(c[0]),
                 cnk_bits(c[1]), cnk_bits(c[2]));
        src += 6;
        a += 32;
        n--;
    } while (n != 0);
    return near;
}

/* 8C03EFA4: njCnkEasyMultiVertexVND8DepthQueue(list, screen): VND8 with the alpha times the depth queue's fade */
Sint32 njCnkEasyMultiVertexVND8DepthQueue(Float f4, Float f5, Float f6, Float f7, NJ_CNK_VLIST *list, Float *screen)
{
    Sint32 n = list->count;
    Float *src = list->src;
    Uint32 a = (Uint32)list->dst;
    Sint32 near = 0;
    Float v[4], nv[4], c[3];
    Float zn, ooz, k, fade;
    Uint32 d;
    CNK_XF_DECL

    CNK_XF_GET();
    k = 0.0078125f;
    do {
        v[0] = src[0];
        v[1] = src[1];
        v[2] = src[2];
        v[3] = 1.0f;
        CNK_FTRV(v, v);
        nv[0] = src[3];
        nv[1] = src[4];
        nv[2] = src[5];
        nv[3] = 0.0f;
        CNK_FTRV(nv, nv);
        nv[3] = 0.0f;
        CNK_MLIGHT(v, nv, c);
        d = ((Uint32 *)src)[6];
        zn = -v[2];
        CNK_DQ_FADE(zn, fade);
        ooz = 1.0f / zn;
        if (1.0f > zn)
            near++;
        c[2] = c[2] * ((Float)(Sint32)(d & 0xFF) * k);
        c[1] = c[1] * ((Float)(Sint32)((d >> 8) & 0xFF) * k);
        c[0] = c[0] * ((Float)(Sint32)((d >> 16) & 0xFF) * k);
        MV_BLOCK(a, cnk_bits(zn), cnk_bits(CNK_FMAC(ooz, screen[0] * v[0], screen[2])),
                 cnk_bits(CNK_FMAC(ooz, screen[1] * v[1], screen[3])), cnk_bits(ooz),
                 cnk_bits((Float)(Sint32)(d >> 24) * k * fade), cnk_bits(c[0]), cnk_bits(c[1]), cnk_bits(c[2]));
        src += 7;
        a += 32;
        n--;
    } while (n != 0);
    return near;
}
