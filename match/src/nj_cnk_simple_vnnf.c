/* nj_cnk_simple_vnnf.c: the Simple chunk model's weighted vertex list (type 0x2C, nj_cnk_simple_vertex.c's sibling): each
   vertex is x y z, a normal and a word: the index of the buffer entry it adds to (low 16 bits) and its weight (high 16
   bits, times nj_tiny). The chunk's flags (head >> 8, a byte) say which part of the blend it is: 0 the first: the entry is
   made of the weighted view position, the weighted rotated normal and the weight; 1 a middle part: the weighted values are
   added to the entry; any other the last: they are added, and the entry is made into the screen vertex of
   nj_cnk_simple_vertex.c (zn, x, y, 1/zn, intensity, its 17th power, the normal's x and minus y). Entries are in the cached
   buffer (nj_cnk_vlist's third word). Returns how many finished vertices have zn <= 1 (here 1.0 > zn is not the test). */
#include "sdk.h"
#include "nj_cnk_simple.h"

extern Float nj_tiny;                       /* 8C11EF44 */

/* the first part: the entry is the weighted values */
#define VNNF_FIRST(e, w, v, nv) { \
    (e)[0] = (v)[0] * (w); \
    (e)[1] = (v)[1] * (w); \
    (e)[2] = (v)[2] * (w); \
    (e)[3] = (w); \
    (e)[4] = (nv)[0] * (w); \
    (e)[5] = (nv)[1] * (w); \
    (e)[6] = (nv)[2] * (w); \
    (e)[7] = nj_tiny; \
}

/* a middle part: the weighted values are added */
#define VNNF_MID(e, w, v, nv) { \
    (e)[0] = CNK_FMAC((w), (v)[0], (e)[0]); \
    (e)[1] = CNK_FMAC((w), (v)[1], (e)[1]); \
    (e)[2] = CNK_FMAC((w), (v)[2], (e)[2]); \
    (e)[4] = CNK_FMAC((w), (nv)[0], (e)[4]); \
    (e)[5] = CNK_FMAC((w), (nv)[1], (e)[5]); \
    (e)[6] = CNK_FMAC((w), (nv)[2], (e)[6]); \
}

/* the last part: the entry plus the weighted v (position) and nv (normal) is finished into the screen vertex; near
   counts when zn is not above 1.0 */
#define VNNF_LAST(e, w, v, nv, light, near) { \
    Float d_[4], q_[4]; \
    Float x_, y_, z_, nx_, ny_, nz_, zn_, ooz_, dot_, p_; \
    d_[0] = (light)->x * (light)->neg_inten; \
    d_[1] = (light)->y * (light)->neg_inten; \
    d_[2] = (light)->z * (light)->neg_inten; \
    d_[3] = 0.0f; \
    x_ = CNK_FMAC((w), (v)[0], (e)[0]); \
    y_ = CNK_FMAC((w), (v)[1], (e)[1]); \
    z_ = CNK_FMAC((w), (v)[2], (e)[2]); \
    nx_ = CNK_FMAC((w), (nv)[0], (e)[4]); \
    ny_ = CNK_FMAC((w), (nv)[1], (e)[5]); \
    nz_ = CNK_FMAC((w), (nv)[2], (e)[6]); \
    zn_ = -z_; \
    ooz_ = 1.0f / zn_; \
    q_[0] = nx_; q_[1] = ny_; q_[2] = nz_; q_[3] = nx_; \
    dot_ = CNK_FIPR(d_, q_); \
    if (!(zn_ > 1.0f)) \
        (near)++; \
    (e)[0] = zn_; \
    (e)[7] = -ny_; \
    (e)[6] = nx_; \
    (e)[4] = dot_; \
    (e)[3] = ooz_; \
    (e)[2] = y_ * _nj_screen_.yad * ooz_ + _nj_screen_.cy; \
    (e)[1] = x_ * _nj_screen_.xad * ooz_ + _nj_screen_.cx; \
    p_ = dot_ * dot_; \
    p_ = p_ * p_; \
    p_ = p_ * p_; \
    p_ = p_ * p_; \
    (e)[5] = p_ * dot_; \
}

Sint32 njCnkSimpleVertexVNNF(NJ_CNK_LIGHT_E *light, Sint32 head);

/* 8C0550B0: njCnkSimpleVertexVNNF(light, head) */
Sint32 njCnkSimpleVertexVNNF(NJ_CNK_LIGHT_E *light, Sint32 head)
{
    Sint32 n = SIMPLE_VLIST(light)->count;
    Float *src = SIMPLE_VLIST(light)->src;
    Float *buf = SIMPLE_VLIST(light)->dst_c;
    Uint32 flag = ((Uint32)head >> 8) & 0xFF;
    Sint32 near = 0;
    Float v[4], nv[4];
    Float w;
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
            VNNF_FIRST(e, w, v, nv);
        } else if (flag == 1) {
            VNNF_MID(e, w, v, nv);
        } else {
            VNNF_LAST(e, w, v, nv, light, near);
        }
        src += 7;
        n--;
    } while (n != 0);
    return near;
}
