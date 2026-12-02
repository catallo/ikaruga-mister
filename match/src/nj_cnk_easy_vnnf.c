/* nj_cnk_easy_vnnf.c: the Easy chunk model's weighted vertex list (type 0x2C; nj_cnk_vertex.c's sibling): each vertex is x y z,
   a normal and a word: the index of the buffer entry it adds to (low 16 bits) and its weight (high 16 bits, times nj_tiny).
   The chunk's flags (head >> 8, a byte): 0 the first part: the entry is the weighted view position and intensity (the
   light, in the model's space, dotted with the normal plus the ambient); 1 a middle part: they are added; any other the
   last: they are added and the entry is made into the screen vertex (x, y, 1/zn, the intensity, at least the ambient).
   Entries are 16 bytes in the cached buffer (nj_cnk_vlist's third word). Returns how many finished vertices have zn <= 1. */
#include "sdk.h"
#include "nj_cnk.h"

extern Float nj_tiny;                       /* 8C11EF44 */

/* 8C0415BC: njCnkEasyVertexVNNF(light, head) */
Sint32 njCnkEasyVertexVNNF(NJ_CNK_LIGHT_E *light, Sint32 head)
{
    Sint32 n;
    Float *src;
    Float *buf;
    Uint32 flag = ((Uint32)head >> 8) & 0xFF;
    Sint32 near = 0;
    Float v[4], d[4], nv[4];
    Float w, zn, ooz, x, y, z, in, l_[4];
    Float *e;
    Uint32 word;
    CNK_XF_DECL

    CNK_XF_GET();
    l_[0] = light->x; l_[1] = light->y; l_[2] = light->z; l_[3] = 0.0f;
    d[0] = CNK_FIPR(l_, cnk_xf_) * light->neg_inten;
    d[1] = CNK_FIPR(l_, cnk_xf_ + 4) * light->neg_inten;
    d[2] = CNK_FIPR(l_, cnk_xf_ + 8) * light->neg_inten;
    d[3] = light->ambient;
    n = nj_cnk_vlist.count;
    src = nj_cnk_vlist.src;
    buf = nj_cnk_vlist.dst_c;
    do {
        v[0] = src[0];
        v[1] = src[1];
        v[2] = src[2];
        v[3] = 1.0f;
        CNK_FTRV(v, v);
        nv[0] = src[3];
        nv[1] = src[4];
        nv[2] = src[5];
        nv[3] = 1.0f;
        in = CNK_FIPR(d, nv);
        word = ((Uint32 *)src)[6];
        e = buf + (Sint32)(Sint16)word * 4;
        w = (Float)(Sint32)(word >> 16) * nj_tiny;
        if (flag == 0) {
            e[3] = in * w;
            e[2] = v[2] * w;
            e[1] = v[1] * w;
            e[0] = v[0] * w;
        } else if (flag == 1) {
            e[0] = CNK_FMAC(w, v[0], e[0]);
            e[1] = CNK_FMAC(w, v[1], e[1]);
            e[2] = CNK_FMAC(w, v[2], e[2]);
            e[3] = CNK_FMAC(w, in, e[3]);
        } else {
            x = CNK_FMAC(w, v[0], e[0]);
            y = CNK_FMAC(w, v[1], e[1]);
            z = CNK_FMAC(w, v[2], e[2]);
            in = CNK_FMAC(w, in, e[3]);
            zn = -z;
            ooz = 1.0f / zn;
            if (!(in > d[3]))
                in = d[3];
            if (!(zn > 1.0f))
                near++;
            e[3] = in;
            e[2] = ooz;
            e[1] = y * _nj_screen_.yad * ooz + _nj_screen_.cy;
            e[0] = x * _nj_screen_.xad * ooz + _nj_screen_.cx;
        }
        src += 7;
        n--;
    } while (n != 0);
    return near;
}
