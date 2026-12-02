/* nj_cnk_simple_vertex.c: the Simple chunk model's vertex lists (nj_cnk_vertex.c's siblings): each chunk's vertices
   through the current matrix (XMTRX) to 32-byte screen vertices (nj_cnk_simple.h), written to the store queue and each
   block sent. The normal ones rotate the normal by the XMTRX too and light it by the single light's direction (scaled
   by minus its intensity; the ambient is not used here): the fifth word is that dot product, the sixth its 17th power.
   Each routine returns how many vertices are not in front of 1.0 (zn <= 1: the near clip's candidates). */
#include "sdk.h"
#include "nj_cnk_simple.h"

/* 8C054D58: njCnkSimpleVertexV(light): vertices of 3 floats (x y z); the fifth word is 1.0, the sixth 0 */
Sint32 njCnkSimpleVertexV(NJ_CNK_LIGHT_E *light)
{
    Sint32 n = SIMPLE_VLIST(light)->count;
    Float *src = SIMPLE_VLIST(light)->src;
    Uint32 a = (Uint32)SIMPLE_VLIST(light)->dst;
    Sint32 near = 0;
    Float v[4];
    Float zn, ooz;
    CNK_XF_DECL

    CNK_XF_GET();
    do {
        v[0] = src[0];
        v[1] = src[1];
        v[2] = src[2];
        v[3] = 1.0f;
        CNK_FTRV(v, v);
        zn = -v[2];
        ooz = 1.0f / zn;
        if (!(zn > 1.0f))
            near++;
        CNK_PUT8(a, cnk_bits(zn), cnk_bits(v[0] * _nj_screen_.xad * ooz + _nj_screen_.cx),
                 cnk_bits(v[1] * _nj_screen_.yad * ooz + _nj_screen_.cy), cnk_bits(ooz), cnk_bits(1.0f), 0,
                 cnk_bits(v[0]), cnk_bits(v[1]));
        SQ_SEND(SQ_PTR(a));
        src += 3;
        a += 32;
        n--;
    } while (n != 0);
    return near;
}

/* 8C054DCC: njCnkSimpleVertexV1(light): as V, with a fourth float in each vertex (x y z, one unused) */
Sint32 njCnkSimpleVertexV1(NJ_CNK_LIGHT_E *light)
{
    Sint32 n = SIMPLE_VLIST(light)->count;
    Float *src = SIMPLE_VLIST(light)->src;
    Uint32 a = (Uint32)SIMPLE_VLIST(light)->dst;
    Sint32 near = 0;
    Float v[4];
    Float zn, ooz;
    CNK_XF_DECL

    CNK_XF_GET();
    do {
        v[0] = src[0];
        v[1] = src[1];
        v[2] = src[2];
        v[3] = 1.0f;
        CNK_FTRV(v, v);
        zn = -v[2];
        ooz = 1.0f / zn;
        if (!(zn > 1.0f))
            near++;
        CNK_PUT8(a, cnk_bits(zn), cnk_bits(v[0] * _nj_screen_.xad * ooz + _nj_screen_.cx),
                 cnk_bits(v[1] * _nj_screen_.yad * ooz + _nj_screen_.cy), cnk_bits(ooz), cnk_bits(1.0f), 0,
                 cnk_bits(v[0]), cnk_bits(v[1]));
        SQ_SEND(SQ_PTR(a));
        src += 4;
        a += 32;
        n--;
    } while (n != 0);
    return near;
}

/* 8C054E40: njCnkSimpleVertexVD8(light): vertices of x y z and a colour word, which becomes the fifth word as it is */
Sint32 njCnkSimpleVertexVD8(NJ_CNK_LIGHT_E *light)
{
    Sint32 n = SIMPLE_VLIST(light)->count;
    Float *src = SIMPLE_VLIST(light)->src;
    Uint32 a = (Uint32)SIMPLE_VLIST(light)->dst;
    Sint32 near = 0;
    Float v[4];
    Float zn, ooz;
    CNK_XF_DECL

    CNK_XF_GET();
    do {
        v[0] = src[0];
        v[1] = src[1];
        v[2] = src[2];
        v[3] = 1.0f;
        CNK_FTRV(v, v);
        zn = -v[2];
        ooz = 1.0f / zn;
        if (!(zn > 1.0f))
            near++;
        CNK_PUT8(a, cnk_bits(zn), cnk_bits(v[0] * _nj_screen_.xad * ooz + _nj_screen_.cx),
                 cnk_bits(v[1] * _nj_screen_.yad * ooz + _nj_screen_.cy), cnk_bits(ooz), ((Uint32 *)src)[3], 0,
                 cnk_bits(v[0]), cnk_bits(v[1]));
        SQ_SEND(SQ_PTR(a));
        src += 4;
        a += 32;
        n--;
    } while (n != 0);
    return near;
}

/* the light's direction times minus its intensity (d[0..2], d[3] = 0) */
#define CNK_SLIGHT(LIGHT, D) { \
    (D)[0] = (LIGHT)->x * (LIGHT)->neg_inten; \
    (D)[1] = (LIGHT)->y * (LIGHT)->neg_inten; \
    (D)[2] = (LIGHT)->z * (LIGHT)->neg_inten; \
    (D)[3] = 0.0f; \
}

/* the intensity to the 17th power: squared four times, then times itself */
static inline Float cnk_pow17(Float d)
{
    Float p = d;
    p = p * p;
    p = p * p;
    p = p * p;
    p = p * p;
    return p * d;
}

/* 8C054EB4: njCnkSimpleVertexVN(light): vertices of x y z nx ny nz; the fifth word is the normal (rotated by the XMTRX)
   dotted with the light's scaled direction, the sixth its 17th power; the sixth and seventh words are the rotated
   normal's x and minus its y. Screen x and y with the game's fmac. Near here is 1.0 > zn (not "not zn > 1.0"). */
Sint32 njCnkSimpleVertexVN(NJ_CNK_LIGHT_E *light)
{
    Sint32 n;
    Float *src;
    Uint32 a;
    Sint32 near = 0;
    Float v[4], d[4], nv[4];
    Float zn, ooz;
    CNK_XF_DECL

    CNK_XF_GET();
    CNK_SLIGHT(light, d);
    n = SIMPLE_VLIST(light)->count;
    src = SIMPLE_VLIST(light)->src;
    a = (Uint32)SIMPLE_VLIST(light)->dst;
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
        zn = -v[2];
        ooz = 1.0f / zn;
        if (1.0f > zn)
            near++;
        CNK_PUT8(a, cnk_bits(zn), cnk_bits(CNK_FMAC(ooz, v[0] * _nj_screen_.xad, _nj_screen_.cx)),
                 cnk_bits(CNK_FMAC(ooz, v[1] * _nj_screen_.yad, _nj_screen_.cy)), cnk_bits(ooz),
                 cnk_bits(CNK_FIPR(d, nv)), cnk_bits(cnk_pow17(CNK_FIPR(d, nv))), cnk_bits(nv[0]),
                 cnk_bits(-nv[1]));
        SQ_SEND(SQ_PTR(a));
        src += 6;
        a += 32;
        n--;
    } while (n != 0);
    return near;
}

/* 8C054F60: njCnkSimpleVertexVN1(light): as VN, with a seventh float in each vertex, and x * xad * ooz + cx with each
   product rounded */
Sint32 njCnkSimpleVertexVN1(NJ_CNK_LIGHT_E *light)
{
    Sint32 n;
    Float *src;
    Uint32 a;
    Sint32 near = 0;
    Float v[4], d[4], nv[4];
    Float zn, ooz;
    CNK_XF_DECL

    CNK_XF_GET();
    CNK_SLIGHT(light, d);
    n = SIMPLE_VLIST(light)->count;
    src = SIMPLE_VLIST(light)->src;
    a = (Uint32)SIMPLE_VLIST(light)->dst;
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
        zn = -v[2];
        ooz = 1.0f / zn;
        if (!(zn > 1.0f))
            near++;
        CNK_PUT8(a, cnk_bits(zn), cnk_bits(v[0] * _nj_screen_.xad * ooz + _nj_screen_.cx),
                 cnk_bits(v[1] * _nj_screen_.yad * ooz + _nj_screen_.cy), cnk_bits(ooz),
                 cnk_bits(CNK_FIPR(d, nv)), cnk_bits(cnk_pow17(CNK_FIPR(d, nv))), cnk_bits(nv[0]),
                 cnk_bits(-nv[1]));
        SQ_SEND(SQ_PTR(a));
        src += 7;
        a += 32;
        n--;
    } while (n != 0);
    return near;
}

/* 8C055010: njCnkSimpleVertexVND8(light): vertices of x y z, a normal and a colour word (the seventh), which becomes the
   fifth word; the sixth word is left alone. The normal is rotated, and its x and minus y are the seventh and eighth
   words. */
Sint32 njCnkSimpleVertexVND8(NJ_CNK_LIGHT_E *light)
{
    Sint32 n = SIMPLE_VLIST(light)->count;
    Float *src = SIMPLE_VLIST(light)->src;
    Uint32 a = (Uint32)SIMPLE_VLIST(light)->dst;
    Sint32 near = 0;
    Float v[4], nv[4];
    Float zn, ooz;
    volatile Uint32 *q;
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
        zn = -v[2];
        ooz = 1.0f / zn;
        if (!(zn > 1.0f))
            near++;
        q = SQ_PTR(a);
        q[0] = cnk_bits(zn);
        q[1] = cnk_bits(v[0] * _nj_screen_.xad * ooz + _nj_screen_.cx);
        q[2] = cnk_bits(v[1] * _nj_screen_.yad * ooz + _nj_screen_.cy);
        q[3] = cnk_bits(ooz);
        q[4] = ((Uint32 *)src)[6];
        q[6] = cnk_bits(nv[0]);
        q[7] = cnk_bits(-nv[1]);
        SQ_SEND(q);
        src += 7;
        a += 32;
        n--;
    } while (n != 0);
    return near;
}
