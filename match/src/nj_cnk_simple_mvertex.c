/* nj_cnk_simple_mvertex.c: the Simple multi-light chunk model's vertex lists (njCnkSimpleMultiVlist's routines, 8C048D5C to
   8C049548): each chunk's vertices (a position and a normal, and for VND8 a diffuse colour word) through the current matrix
   (XMTRX) and lit by the Simple multi-light set (nj_mat_b: the same walk of its lights as the Easy set's CNK_MLIGHT, the
   flags at 0x50 and the lights from 0x60). Each vertex is a 64-byte record of 16 words in the screen-vertex buffer, written
   through the store queue: 0 zn (minus the view z), 1 and 2 the screen x and y, 3 1 / zn, 4 1.0 (VND8: the alpha, the colour
   word's over 128; the DepthQueue ones times the depth queue's fade), 5 to 7 the colour the lights make, 8 and 9 the view x and
   y, 10 the normal's x, 11 minus its y, 12 its z (the normal as the XMTRX turns it), 13 to 15 the colour minus one. Each
   routine returns how many vertices are not in front of 1.0 (zn below 1: the near clip's candidates). The game also
   invalidates the buffer's cache lines (ocbi): nothing changes. */
#include "sdk.h"
#include "nj_cnk_multi.h"

extern Uint32 nj_mat_b[48];                 /* 8C130B20: the Simple multi-light set (flags at word 20, lights from 0x60) */

/* the Simple multi-light sum for the view-space point P and normal N: CNK_MLIGHT over nj_mat_b (see nj_cnk_multi.h) */
#define SMV_MLIGHT(P, N, C) { \
    Uint32 f_ = nj_mat_b[20]; \
    Float *l_ = (Float *)((Uint8 *)nj_mat_b + 0x60); \
    Float d_[4]; \
    Float dot_, inv_, d2_; \
    Sint32 in_, far_; \
    (C)[0] = 0.0f; (C)[1] = 0.0f; (C)[2] = 0.0f; \
    for (;;) { \
        Uint32 on_ = f_ & 1, pt_ = f_ & 2, last_ = f_ & 4; \
        f_ = (f_ >> 3) | (f_ << 29); \
        if (on_) { \
            if (pt_ == 0) { \
                d_[0] = l_[0]; d_[1] = l_[1]; d_[2] = l_[2]; d_[3] = 0.0f; \
                dot_ = CNK_FIPR(d_, (N)); \
                if (0.0f > dot_) { \
                    (C)[0] = CNK_FMAC(-dot_, l_[5], (C)[0]); \
                    (C)[1] = CNK_FMAC(-dot_, l_[6], (C)[1]); \
                    (C)[2] = CNK_FMAC(-dot_, l_[7], (C)[2]); \
                } \
            } else { \
                d_[0] = l_[0] - (P)[0]; d_[1] = l_[1] - (P)[1]; d_[2] = l_[2] - (P)[2]; d_[3] = 0.0f; \
                dot_ = CNK_FIPR(d_, (N)); \
                d2_ = CNK_FIPR(d_, d_); \
                in_ = l_[3] > d2_; \
                far_ = d2_ > l_[4]; \
                CNK_FSRRA(d2_); \
                inv_ = d2_; \
                if (dot_ > 0.0f && in_) { \
                    dot_ = dot_ * inv_; \
                    inv_ = inv_ * inv_; \
                    if (far_) { \
                        dot_ = dot_ * l_[4]; \
                        dot_ = dot_ * inv_; \
                    } \
                    (C)[0] = CNK_FMAC(dot_, l_[5], (C)[0]); \
                    (C)[1] = CNK_FMAC(dot_, l_[6], (C)[1]); \
                    (C)[2] = CNK_FMAC(dot_, l_[7], (C)[2]); \
                } \
            } \
        } \
        if (last_) \
            break; \
        l_ += 8; \
    } \
}

/* the vertex's record at store-queue address S (64 bytes: its two 32-byte blocks are sent, as the game's pref does) */
#define SMV_RECORD(S, ZN, X, Y, OOZ, C, VX, VY, NX, NY, NZ) SMV_RECORD8(S, ZN, X, Y, OOZ, C, VX, VY, NX, NY, NZ, 1.0f)

#define SMV_RECORD8(S, ZN, X, Y, OOZ, C, VX, VY, NX, NY, NZ, A) { \
    Uint32 s_ = (S); \
    volatile Uint32 *q0_ = (volatile Uint32 *)SQ_PTR(s_); \
    volatile Uint32 *q1_ = (volatile Uint32 *)SQ_PTR(s_ + 32); \
    q0_[0] = cnk_bits(ZN); \
    q0_[1] = cnk_bits(X); \
    q0_[2] = cnk_bits(Y); \
    q0_[3] = cnk_bits(OOZ); \
    q0_[4] = cnk_bits(A); \
    q0_[5] = cnk_bits((C)[0]); \
    q0_[6] = cnk_bits((C)[1]); \
    q0_[7] = cnk_bits((C)[2]); \
    q1_[0] = cnk_bits(VX); \
    q1_[1] = cnk_bits(VY); \
    q1_[2] = cnk_bits(NX); \
    q1_[3] = cnk_bits(-(NY)); \
    q1_[4] = cnk_bits(NZ); \
    q1_[5] = cnk_bits((C)[0] - 1.0f); \
    q1_[6] = cnk_bits((C)[1] - 1.0f); \
    q1_[7] = cnk_bits((C)[2] - 1.0f); \
    SQ_SEND(q0_); \
    SQ_SEND(q1_); \
}

/* 8C048D5C: njCnkSimpleMultiVertexVN(f4..f7, list, screen): vertices of x y z nx ny nz, 24 bytes each in the source */
Sint32 njCnkSimpleMultiVertexVN(Float f4, Float f5, Float f6, Float f7, NJ_CNK_VLIST *list, Float *screen)
{
    Sint32 n = list->count;
    Float *src = list->src;
    Uint32 s = (Uint32)list->dst;
    Sint32 near = 0;
    Float v[4], nv[4], c[3];
    Float zn, ooz, x, y;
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
        SMV_MLIGHT(v, nv, c);
        zn = -v[2];
        ooz = 1.0f / zn;
        if (1.0f > zn)
            near++;
        x = CNK_FMAC(ooz, screen[0] * v[0], screen[2]);
        y = CNK_FMAC(ooz, screen[1] * v[1], screen[3]);
        SMV_RECORD(s, zn, x, y, ooz, c, v[0], v[1], nv[0], nv[1], nv[2]);
        src += 6;
        s += 64;
        n--;
    } while (n != 0);
    return near;
}

/* 8C048EA4: njCnkSimpleMultiVertexVND8(f4..f7, list, screen): vertices of x y z nx ny nz and a diffuse colour word (b, g, r,
   a from the low byte up): the colour the lights make is scaled by the word's channels over 128, and the alpha is the
   word's top byte over 128 (word 4) */
Sint32 njCnkSimpleMultiVertexVND8(Float f4, Float f5, Float f6, Float f7, NJ_CNK_VLIST *list, Float *screen)
{
    Sint32 n = list->count;
    Float *src = list->src;
    Uint32 s = (Uint32)list->dst;
    Sint32 near = 0;
    Float v[4], nv[4], c[3];
    Float zn, ooz, x, y, k;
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
        SMV_MLIGHT(v, nv, c);
        d = ((Uint32 *)src)[6];
        zn = -v[2];
        ooz = 1.0f / zn;
        if (1.0f > zn)
            near++;
        c[2] = c[2] * ((Float)(Sint32)(d & 0xFF) * k);
        c[1] = c[1] * ((Float)(Sint32)((d >> 8) & 0xFF) * k);
        c[0] = c[0] * ((Float)(Sint32)((d >> 16) & 0xFF) * k);
        x = CNK_FMAC(ooz, screen[0] * v[0], screen[2]);
        y = CNK_FMAC(ooz, screen[1] * v[1], screen[3]);
        SMV_RECORD8(s, zn, x, y, ooz, c, v[0], v[1], nv[0], nv[1], nv[2], (Float)(Sint32)(d >> 24) * k);
        src += 7;
        s += 64;
        n--;
    } while (n != 0);
    return near;
}

/* 8C0491F0: njCnkSimpleMultiVertexVNDepthQueue(f4..f7, list, screen): VN with the depth queue's fade as the alpha (word 4) */
Sint32 njCnkSimpleMultiVertexVNDepthQueue(Float f4, Float f5, Float f6, Float f7, NJ_CNK_VLIST *list, Float *screen)
{
    Sint32 n = list->count;
    Float *src = list->src;
    Uint32 s = (Uint32)list->dst;
    Sint32 near = 0;
    Float v[4], nv[4], c[3];
    Float zn, ooz, x, y, fade;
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
        SMV_MLIGHT(v, nv, c);
        zn = -v[2];
        CNK_DQ_FADE(zn, fade);
        ooz = 1.0f / zn;
        if (1.0f > zn)
            near++;
        x = CNK_FMAC(ooz, screen[0] * v[0], screen[2]);
        y = CNK_FMAC(ooz, screen[1] * v[1], screen[3]);
        SMV_RECORD8(s, zn, x, y, ooz, c, v[0], v[1], nv[0], nv[1], nv[2], fade);
        src += 6;
        s += 64;
        n--;
    } while (n != 0);
    return near;
}

/* 8C049030: njCnkSimpleMultiVertexVND8DepthQueue(f4..f7, list, screen): VND8 with the alpha times the depth queue's fade */
Sint32 njCnkSimpleMultiVertexVND8DepthQueue(Float f4, Float f5, Float f6, Float f7, NJ_CNK_VLIST *list, Float *screen)
{
    Sint32 n = list->count;
    Float *src = list->src;
    Uint32 s = (Uint32)list->dst;
    Sint32 near = 0;
    Float v[4], nv[4], c[3];
    Float zn, ooz, x, y, k, fade;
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
        SMV_MLIGHT(v, nv, c);
        d = ((Uint32 *)src)[6];
        zn = -v[2];
        CNK_DQ_FADE(zn, fade);
        ooz = 1.0f / zn;
        if (1.0f > zn)
            near++;
        c[2] = c[2] * ((Float)(Sint32)(d & 0xFF) * k);
        c[1] = c[1] * ((Float)(Sint32)((d >> 8) & 0xFF) * k);
        c[0] = c[0] * ((Float)(Sint32)((d >> 16) & 0xFF) * k);
        x = CNK_FMAC(ooz, screen[0] * v[0], screen[2]);
        y = CNK_FMAC(ooz, screen[1] * v[1], screen[3]);
        SMV_RECORD8(s, zn, x, y, ooz, c, v[0], v[1], nv[0], nv[1], nv[2], (Float)(Sint32)(d >> 24) * k * fade);
        src += 7;
        s += 64;
        n--;
    } while (n != 0);
    return near;
}

/* the weighted vertex's entry (64 bytes, in the cached buffer, not the store queue) for the NF forms: the index is the word's
   low 16 bits (signed), the weight its high 16 bits times nj_tiny. Flag 0 (the first part) writes words 4 to 7 (the
   weighted view x and z, normal x and z); flag 1 (a middle part) adds to words 0, 1, 4 and 5; any other flag (the last part)
   adds the weighted view position to words 0 to 2 and normal to 4 to 6, lights the result and writes the screen vertex
   (the record of the VN form, the second block as the listing has it: x and normal x and z, and the green minus one). */
#define SMV_NF_ENTRY(WORD, BUF, E, W) { \
    E = (Float *)((Uint8 *)(BUF) + (Sint32)(Sint16)(WORD) * 64); \
    W = (Float)(Sint32)((WORD) >> 16) * nj_tiny; \
}

extern Float nj_tiny;                       /* 8C11EF44 */

/* the screen vertex the last part makes in its entry E: the VN record's sixteen words (SMV_RECORD8), the entry being the
   cached buffer's rather than the store queue's; the colour minus A (the depth queue's fade in the DepthQueue form: the game's
   last part subtracts the fade it holds, not 1.0) */
#define SMV_NF_RECORD(E, ZN, X, Y, OOZ, C, VX, VY, NX, NY, NZ, A) { \
    Float *e_ = (E); \
    e_[0] = (ZN); \
    e_[1] = (X); \
    e_[2] = (Y); \
    e_[3] = (OOZ); \
    e_[4] = (A); \
    e_[5] = (C)[0]; \
    e_[6] = (C)[1]; \
    e_[7] = (C)[2]; \
    e_[8] = (VX); \
    e_[9] = (VY); \
    e_[10] = (NX); \
    e_[11] = -(NY); \
    e_[12] = (NZ); \
    e_[13] = (C)[0] - (A); \
    e_[14] = (C)[1] - (A); \
    e_[15] = (C)[2] - (A); \
}

/* 8C04936C: njCnkSimpleMultiVertexVNNF(f4..f7, list, head, screen): as VN, the vertices weighted into their entries */
Sint32 njCnkSimpleMultiVertexVNNF(Float f4, Float f5, Float f6, Float f7, NJ_CNK_VLIST *list, Sint32 head, Float *screen)
{
    Sint32 n = list->count;
    Float *src = list->src;
    Float *buf = list->dst_c;
    Uint32 flag = ((Uint32)head >> 8) & 0xFF;
    Sint32 near = 0;
    Float v[4], nv[4], c[3];
    Float w, zn, ooz, x, y;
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
        SMV_NF_ENTRY(word, buf, e, w);
        if (flag == 0) {
            e[0] = w * v[0];
            e[1] = w * v[1];
            e[2] = w * v[2];
            e[3] = v[3];
            e[4] = w * nv[0];
            e[5] = w * nv[1];
            e[6] = w * nv[2];
            e[7] = nv[3];
        } else if (flag == 1) {
            e[0] = CNK_FMAC(w, v[0], e[0]);
            e[1] = CNK_FMAC(w, v[1], e[1]);
            e[2] = CNK_FMAC(w, v[2], e[2]);
            e[4] = CNK_FMAC(w, nv[0], e[4]);
            e[5] = CNK_FMAC(w, nv[1], e[5]);
            e[6] = CNK_FMAC(w, nv[2], e[6]);
        } else {
            v[0] = CNK_FMAC(w, v[0], e[0]);
            v[1] = CNK_FMAC(w, v[1], e[1]);
            v[2] = CNK_FMAC(w, v[2], e[2]);
            nv[0] = CNK_FMAC(w, nv[0], e[4]);
            nv[1] = CNK_FMAC(w, nv[1], e[5]);
            nv[2] = CNK_FMAC(w, nv[2], e[6]);
            SMV_MLIGHT(v, nv, c);
            zn = -v[2];
            ooz = 1.0f / zn;
            if (1.0f > zn)
                near++;
            x = CNK_FMAC(ooz, screen[0] * v[0], screen[2]);
            y = CNK_FMAC(ooz, screen[1] * v[1], screen[3]);
            SMV_NF_RECORD(e, zn, x, y, ooz, c, v[0], v[1], nv[0], nv[1], nv[2], 1.0f);
        }
        src += 7;
        n--;
    } while (n != 0);
    return near;
}

/* 8C049548: njCnkSimpleMultiVertexVNNFDepthQueue(f4..f7, list, head, screen): VNNF with the depth queue's fade as word 4 of
   the last part's record */
Sint32 njCnkSimpleMultiVertexVNNFDepthQueue(Float f4, Float f5, Float f6, Float f7, NJ_CNK_VLIST *list, Sint32 head,
                                            Float *screen)
{
    Sint32 n = list->count;
    Float *src = list->src;
    Float *buf = list->dst_c;
    Uint32 flag = ((Uint32)head >> 8) & 0xFF;
    Sint32 near = 0;
    Float v[4], nv[4], c[3];
    Float w, zn, ooz, x, y, fade;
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
        SMV_NF_ENTRY(word, buf, e, w);
        if (flag == 0) {
            e[0] = w * v[0];
            e[1] = w * v[1];
            e[2] = w * v[2];
            e[3] = v[3];
            e[4] = w * nv[0];
            e[5] = w * nv[1];
            e[6] = w * nv[2];
            e[7] = nv[3];
        } else if (flag == 1) {
            e[0] = CNK_FMAC(w, v[0], e[0]);
            e[1] = CNK_FMAC(w, v[1], e[1]);
            e[2] = CNK_FMAC(w, v[2], e[2]);
            e[4] = CNK_FMAC(w, nv[0], e[4]);
            e[5] = CNK_FMAC(w, nv[1], e[5]);
            e[6] = CNK_FMAC(w, nv[2], e[6]);
        } else {
            v[0] = CNK_FMAC(w, v[0], e[0]);
            v[1] = CNK_FMAC(w, v[1], e[1]);
            v[2] = CNK_FMAC(w, v[2], e[2]);
            nv[0] = CNK_FMAC(w, nv[0], e[4]);
            nv[1] = CNK_FMAC(w, nv[1], e[5]);
            nv[2] = CNK_FMAC(w, nv[2], e[6]);
            SMV_MLIGHT(v, nv, c);
            zn = -v[2];
            CNK_DQ_FADE(zn, fade);
            ooz = 1.0f / zn;
            if (1.0f > zn)
                near++;
            x = CNK_FMAC(ooz, screen[0] * v[0], screen[2]);
            y = CNK_FMAC(ooz, screen[1] * v[1], screen[3]);
            SMV_NF_RECORD(e, zn, x, y, ooz, c, v[0], v[1], nv[0], nv[1], nv[2], fade);
        }
        src += 7;
        n--;
    } while (n != 0);
    return near;
}
