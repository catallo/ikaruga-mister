/* nj_cnk_mvnnf.c: the multi-light Easy chunk model's weighted vertex lists (type 0x2C; nj_cnk_mvertex.c's siblings): each vertex
   is x y z, a normal and a word: the index of the buffer entry it adds to (low 16 bits) and its weight (high 16 bits, times
   nj_tiny). The entries are 32 bytes in the cached buffer (the list's third word). The chunk's flags (head >> 8, a byte): 0
   the first part: the entry holds the weighted view position (words 0 to 2) and normal (4 to 6), words 3 and 7 the fourth
   outputs of the matrix products (not weighted); 1 a middle part: the weighted values are added; any other the last: they
   are added and the entry is made into the screen vertex of nj_cnk_mvertex.c (zn, x, y, 1/zn, 1.0 or the depth queue's
   fade, the colour the lights make). Returns how many finished vertices are nearer than 1.0 (zn below 1). */
#include "sdk.h"
#include "nj_cnk_multi.h"

extern Float nj_tiny;                       /* 8C11EF44 */

/* the first part, a middle part */
#define MVNNF_FIRST(E, W, V, NV) { \
    (E)[0] = (V)[0] * (W); \
    (E)[1] = (V)[1] * (W); \
    (E)[2] = (V)[2] * (W); \
    (E)[3] = (V)[3]; \
    (E)[4] = (NV)[0] * (W); \
    (E)[5] = (NV)[1] * (W); \
    (E)[6] = (NV)[2] * (W); \
    (E)[7] = (NV)[3]; \
}

#define MVNNF_MID(E, W, V, NV) { \
    (E)[0] = CNK_FMAC((W), (V)[0], (E)[0]); \
    (E)[1] = CNK_FMAC((W), (V)[1], (E)[1]); \
    (E)[2] = CNK_FMAC((W), (V)[2], (E)[2]); \
    (E)[4] = CNK_FMAC((W), (NV)[0], (E)[4]); \
    (E)[5] = CNK_FMAC((W), (NV)[1], (E)[5]); \
    (E)[6] = CNK_FMAC((W), (NV)[2], (E)[6]); \
}

/* 8C03F29C: njCnkEasyMultiVertexVNNF(f4, f5, f6, f7, list, head, screen) (the four floats are not used) */
Sint32 njCnkEasyMultiVertexVNNF(Float f4, Float f5, Float f6, Float f7, NJ_CNK_VLIST *list, Sint32 head, Float *screen)
{
    Sint32 n = list->count;
    Float *src = list->src;
    Float *buf = list->dst_c;
    Uint32 flag = ((Uint32)head >> 8) & 0xFF;
    Sint32 near = 0;
    Float v[4], nv[4], c[3];
    Float w, zn, ooz;
    Float *e;
    Uint32 word;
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
        word = ((Uint32 *)src)[6];
        e = buf + (Sint32)(Sint16)word * 8;
        w = (Float)(Sint32)(word >> 16) * nj_tiny;
        if (flag == 0) {
            MVNNF_FIRST(e, w, v, nv);
        } else if (flag == 1) {
            MVNNF_MID(e, w, v, nv);
        } else {
            v[0] = CNK_FMAC(w, v[0], e[0]);
            v[1] = CNK_FMAC(w, v[1], e[1]);
            v[2] = CNK_FMAC(w, v[2], e[2]);
            nv[0] = CNK_FMAC(w, nv[0], e[4]);
            nv[1] = CNK_FMAC(w, nv[1], e[5]);
            nv[2] = CNK_FMAC(w, nv[2], e[6]);
            nv[3] = 0.0f;
            CNK_MLIGHT(v, nv, c);
            zn = -v[2];
            ooz = 1.0f / zn;
            if (1.0f > zn)
                near++;
            e[7] = c[2];
            e[6] = c[1];
            e[5] = c[0];
            e[4] = 1.0f;
            e[3] = ooz;
            e[2] = CNK_FMAC(ooz, screen[1] * v[1], screen[3]);
            e[1] = CNK_FMAC(ooz, screen[0] * v[0], screen[2]);
            e[0] = zn;
        }
        src += 7;
        n--;
    } while (n != 0);
    return near;
}

/* 8C03F460: njCnkEasyMultiVertexVNNFDepthQueue(f4, f5, f6, f7, list, head, screen): as VNNF, the last part's fourth word the
   depth queue's fade of zn instead of 1.0 */
Sint32 njCnkEasyMultiVertexVNNFDepthQueue(Float f4, Float f5, Float f6, Float f7, NJ_CNK_VLIST *list, Sint32 head,
                                          Float *screen)
{
    Sint32 n = list->count;
    Float *src = list->src;
    Float *buf = list->dst_c;
    Uint32 flag = ((Uint32)head >> 8) & 0xFF;
    Sint32 near = 0;
    Float v[4], nv[4], c[3];
    Float w, zn, ooz, fade;
    Float *e;
    Uint32 word;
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
        word = ((Uint32 *)src)[6];
        e = buf + (Sint32)(Sint16)word * 8;
        w = (Float)(Sint32)(word >> 16) * nj_tiny;
        if (flag == 0) {
            MVNNF_FIRST(e, w, v, nv);
        } else if (flag == 1) {
            MVNNF_MID(e, w, v, nv);
        } else {
            v[0] = CNK_FMAC(w, v[0], e[0]);
            v[1] = CNK_FMAC(w, v[1], e[1]);
            v[2] = CNK_FMAC(w, v[2], e[2]);
            nv[0] = CNK_FMAC(w, nv[0], e[4]);
            nv[1] = CNK_FMAC(w, nv[1], e[5]);
            nv[2] = CNK_FMAC(w, nv[2], e[6]);
            nv[3] = 0.0f;
            CNK_MLIGHT(v, nv, c);
            zn = -v[2];
            CNK_DQ_FADE(zn, fade);
            ooz = 1.0f / zn;
            if (1.0f > zn)
                near++;
            e[7] = c[2];
            e[6] = c[1];
            e[5] = c[0];
            e[4] = fade;
            e[3] = ooz;
            e[2] = CNK_FMAC(ooz, screen[1] * v[1], screen[3]);
            e[1] = CNK_FMAC(ooz, screen[0] * v[0], screen[2]);
            e[0] = zn;
        }
        src += 7;
        n--;
    } while (n != 0);
    return near;
}
