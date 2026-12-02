/* nj_cnk_vertex.c: the Easy chunk model's vertex lists: each chunk's vertices (a position, and a normal or a diffuse
   colour) through the current matrix (XMTRX) to screen vertices: x, y, 1/zn (zn is minus the view z), and a fourth word:
   1.0, the colour word as it is, or the light's intensity (the light's direction in the model's space dotted with the
   normal, with the ambient as the least). Entries are 16 bytes, written to the store queue (the buffer is main RAM) and
   each 32-byte block sent when its second entry is written, and the last one when the count is odd. Each routine returns
   how many vertices are not in front of 1.0 (zn <= 1: the near clip's candidates).
   The game also prefetches the source (pref) and invalidates the buffer's cache lines (ocbi): neither changes what is
   stored. The light is the Easy single light; the list's state (count, vertices, the buffer) is nj_cnk_vlist. */
#include "sdk.h"
#include "nj_cnk.h"

NJ_CNK_VLIST nj_cnk_vlist;                  /* 8C11EFD0 */

#ifndef __MWERKS__
static Sint32 cnk_easy_vertices_fast(NJ_CNK_LIGHT_E *light, int stride, int kind, int cw);
#define CNK_FAST(STRIDE, KIND, CW) if (cnk_plain()) return cnk_easy_vertices_fast(light, (STRIDE), (KIND), (CW));
#else
#define CNK_FAST(STRIDE, KIND, CW)
#endif

/* 8C04123C: njCnkEasyVertexV(light): vertices of 3 floats (x y z); the fourth word is 1.0. x * xad * ooz + cx, each
   product rounded (as the game's fmul and fadd do). */
Sint32 njCnkEasyVertexV(NJ_CNK_LIGHT_E *light)
{
    Sint32 n = nj_cnk_vlist.count;
    Float *src = nj_cnk_vlist.src;
    Uint32 a = (Uint32)nj_cnk_vlist.dst;
    Sint32 near = 0;
    Sint32 i = 0;
    Float v[4];
    Float zn, ooz;
    CNK_XF_DECL

    CNK_FAST(3, 0, 0)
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
        CNK_PUT4(a, cnk_bits(v[0] * _nj_screen_.xad * ooz + _nj_screen_.cx),
                 cnk_bits(v[1] * _nj_screen_.yad * ooz + _nj_screen_.cy), cnk_bits(ooz), cnk_bits(1.0f));
        i++;
        if ((i & 1) == 0)
            CNK_FLUSH(a);
        src += 3;
        a += 16;
        n--;
    } while (n != 0);
    if (i & 1)
        CNK_FLUSH(a);
    return near;
}

/* 8C0412B8: njCnkEasyVertexV1(light): as V, with a fourth float in each vertex (x y z, one unused) */
Sint32 njCnkEasyVertexV1(NJ_CNK_LIGHT_E *light)
{
    Sint32 n = nj_cnk_vlist.count;
    Float *src = nj_cnk_vlist.src;
    Uint32 a = (Uint32)nj_cnk_vlist.dst;
    Sint32 near = 0;
    Sint32 i = 0;
    Float v[4];
    Float zn, ooz;
    CNK_XF_DECL

    CNK_FAST(4, 0, 0)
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
        CNK_PUT4(a, cnk_bits(v[0] * _nj_screen_.xad * ooz + _nj_screen_.cx),
                 cnk_bits(v[1] * _nj_screen_.yad * ooz + _nj_screen_.cy), cnk_bits(ooz), cnk_bits(1.0f));
        i++;
        if ((i & 1) == 0)
            CNK_FLUSH(a);
        src += 4;
        a += 16;
        n--;
    } while (n != 0);
    if (i & 1)
        CNK_FLUSH(a);
    return near;
}

/* 8C041334: njCnkEasyVertexVD8(light): vertices of x y z and a colour word (diffuse, 8 bits a channel), which becomes the
   entry's fourth word as it is. x * xad * ooz + cx is the game's fmac: ooz * (x * xad) + cx, the product not rounded. */
Sint32 njCnkEasyVertexVD8(NJ_CNK_LIGHT_E *light)
{
    Sint32 n = nj_cnk_vlist.count;
    Float *src = nj_cnk_vlist.src;
    Uint32 a = (Uint32)nj_cnk_vlist.dst;
    Sint32 near = 0;
    Sint32 i = 0;
    Float v[4];
    Float zn, ooz;
    CNK_XF_DECL

    CNK_FAST(4, 1, 3)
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
        CNK_PUT4(a, cnk_bits(CNK_FMAC(ooz, v[0] * _nj_screen_.xad, _nj_screen_.cx)),
                 cnk_bits(CNK_FMAC(ooz, v[1] * _nj_screen_.yad, _nj_screen_.cy)), cnk_bits(ooz),
                 ((Uint32 *)src)[3]);
        i++;
        if ((i & 1) == 0)
            CNK_FLUSH(a);
        src += 4;
        a += 16;
        n--;
    } while (n != 0);
    if (i & 1)
        CNK_FLUSH(a);
    return near;
}

/* the light's direction in the model's space times minus its intensity (d[0..2]) and the ambient (d[3]): the light
   dotted with each of the XMTRX's first three columns (the XMTRX holds the model's matrix, so this is the matrix's
   transpose times the light: the light in the model's space for a rotation), then scaled */
#define CNK_LIGHT_MODEL(LIGHT, D) { \
    Float l_[4]; \
    l_[0] = (LIGHT)->x; l_[1] = (LIGHT)->y; l_[2] = (LIGHT)->z; l_[3] = 0.0f; \
    (D)[0] = CNK_FIPR(l_, cnk_xf_) * (LIGHT)->neg_inten; \
    (D)[1] = CNK_FIPR(l_, cnk_xf_ + 4) * (LIGHT)->neg_inten; \
    (D)[2] = CNK_FIPR(l_, cnk_xf_ + 8) * (LIGHT)->neg_inten; \
    (D)[3] = (LIGHT)->ambient; \
}

#ifndef __MWERKS__
/* The port's, with ika_draw_plain (nj_cnk.h): a chunk's vertices in the host's own single precision, the transform
   four floats at a time where the host has NEON, written straight to the screen-vertex buffer in main RAM (where the
   store queue's blocks go: host/ta.c's ika_sq_send), not a block at a time through the queue. The matrix's columns
   are scaled once (x by xad, y by yad, z by -1), so a vertex is three multiply-adds, a division, and one more
   multiply-add for the screen's centre. stride: a vertex's floats. kind: the fourth word: 0 1.0; 1 the word at
   src[cw] as it is (a colour); 2 the light's intensity, the direction dotted with the normal at src[3..5] plus the
   ambient, at least the ambient. The game's routines above and below stay as they are for the SH-4's bits. */
#if defined(__ARM_NEON) || defined(__ARM_NEON__)
#include <easy_vtx_neon.h>
#endif
static Sint32 cnk_easy_vertices_fast(NJ_CNK_LIGHT_E *light, int stride, int kind, int cw)
{
    Sint32 n = nj_cnk_vlist.count;
    const Float *src = nj_cnk_vlist.src;
    Uint32 a = (Uint32)nj_cnk_vlist.dst;
    Float *out = (Float *)((a & 0xFC000000u) == 0xE0000000u ? 0x8C000000u + (a & 0x03FFFFFFu) : a);
    Sint32 near = 0;
    Float d[4];
    Float xad = _nj_screen_.xad, yad = _nj_screen_.yad, cx = _nj_screen_.cx, cy = _nj_screen_.cy;
    CNK_XF_DECL

    CNK_XF_GET();
    d[0] = d[1] = d[2] = d[3] = 0.0f;
    if (kind == 2)
        CNK_LIGHT_MODEL(light, d);
    {
#if defined(__ARM_NEON) || defined(__ARM_NEON__)
        /* NEON from start to end (port/include/easy_vtx_neon.h): the divide too, and the light */
        EASY_XF xf;
        float32x4_t dv = vld1q_f32(d);
        easy_xf_set(&xf, cnk_xf_, xad, yad, cx, cy);
        /* four at once where a vertex is x y z, or x y z and the word that goes out as it is */
        if (stride == 4 && (kind == 0 || (kind == 1 && cw == 3))) {
            float32x4_t one = vdupq_n_f32(1.0f);
            for (; n >= 4; n -= 4, src += 16, out += 16) {
                float32x4x4_t s = vld4q_f32(src);
                vst4q_f32(out, easy_xf_four(&xf, s.val[0], s.val[1], s.val[2], kind == 1 ? s.val[3] : one));
            }
        } else if (stride == 3 && kind == 0) {
            float32x4_t one = vdupq_n_f32(1.0f);
            for (; n >= 4; n -= 4, src += 12, out += 16) {
                float32x4x3_t s = vld3q_f32(src);
                vst4q_f32(out, easy_xf_four(&xf, s.val[0], s.val[1], s.val[2], one));
            }
        }
        if (n == 0)
            return easy_xf_near(&xf);
        do {
            vst1q_f32(out, easy_xf_vertex(&xf, src));
            if (kind == 2)
                vst1_lane_f32(out + 3, easy_xf_light(dv, src + 3), 0);
            else if (kind == 1)
                ((Uint32 *)out)[3] = ((const Uint32 *)src)[cw];
            else
                ((Uint32 *)out)[3] = 0x3F800000;
            src += stride;
            out += 4;
            n--;
        } while (n != 0);
        return easy_xf_near(&xf);
#else
        Float m[16];
        int k;
        for (k = 0; k < 16; k++)
            m[k] = cnk_xf_[k] * ((k & 3) == 0 ? xad : (k & 3) == 1 ? yad : (k & 3) == 2 ? -1.0f : 1.0f);
        do {
            Float x = src[0], y = src[1], z = src[2];
            Float zn = x * m[2] + y * m[6] + z * m[10] + m[14], ooz = 1.0f / zn;
            out[0] = (x * m[0] + y * m[4] + z * m[8] + m[12]) * ooz + cx;
            out[1] = (x * m[1] + y * m[5] + z * m[9] + m[13]) * ooz + cy;
            out[2] = ooz;
            if (!(zn > 1.0f))
                near++;
            if (kind == 2) {
                Float in = d[0] * src[3] + d[1] * src[4] + d[2] * src[5] + d[3];
                if (!(in > d[3]))
                    in = d[3];
                out[3] = in;
            } else if (kind == 1) {
                ((Uint32 *)out)[3] = ((const Uint32 *)src)[cw];
            } else {
                out[3] = 1.0f;
            }
            src += stride;
            out += 4;
            n--;
        } while (n != 0);
#endif
    }
    return near;
}
#endif

/* 8C0413B0: njCnkEasyVertexVN(light): vertices of x y z nx ny nz; the fourth word is the intensity: the light dotted
   with the normal plus the ambient, but at least the ambient. Screen x and y with the game's fmac. */
Sint32 njCnkEasyVertexVN(NJ_CNK_LIGHT_E *light)
{
    Sint32 n;
    Float *src;
    Uint32 a;
    Sint32 near = 0;
    Sint32 i = 0;
    Float v[4], d[4], nv[4];
    Float zn, ooz;
    CNK_XF_DECL

    CNK_FAST(6, 2, 0)
    CNK_XF_GET();
    CNK_LIGHT_MODEL(light, d);
    n = nj_cnk_vlist.count;
    src = nj_cnk_vlist.src;
    a = (Uint32)nj_cnk_vlist.dst;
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
        zn = -v[2];
        ooz = 1.0f / zn;
        nv[3] = CNK_FIPR(d, nv);
        if (!(nv[3] > d[3]))
            nv[3] = d[3];
        if (!(zn > 1.0f))
            near++;
        CNK_PUT4(a, cnk_bits(CNK_FMAC(ooz, v[0] * _nj_screen_.xad, _nj_screen_.cx)),
                 cnk_bits(CNK_FMAC(ooz, v[1] * _nj_screen_.yad, _nj_screen_.cy)), cnk_bits(ooz), cnk_bits(nv[3]));
        i++;
        if ((i & 1) == 0)
            CNK_FLUSH(a);
        src += 6;
        a += 16;
        n--;
    } while (n != 0);
    if (i & 1)
        CNK_FLUSH(a);
    return near;
}

/* 8C041478: njCnkEasyVertexVN1(light): as VN, with a seventh float in each vertex, and x * xad * ooz + cx with each
   product rounded */
Sint32 njCnkEasyVertexVN1(NJ_CNK_LIGHT_E *light)
{
    Sint32 n;
    Float *src;
    Uint32 a;
    Sint32 near = 0;
    Sint32 i = 0;
    Float v[4], d[4], nv[4];
    Float zn, ooz;
    CNK_XF_DECL

    CNK_FAST(7, 2, 0)
    CNK_XF_GET();
    CNK_LIGHT_MODEL(light, d);
    n = nj_cnk_vlist.count;
    src = nj_cnk_vlist.src;
    a = (Uint32)nj_cnk_vlist.dst;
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
        nv[3] = CNK_FIPR(d, nv);
        zn = -v[2];
        ooz = 1.0f / zn;
        if (!(nv[3] > d[3]))
            nv[3] = d[3];
        if (!(zn > 1.0f))
            near++;
        CNK_PUT4(a, cnk_bits(v[0] * _nj_screen_.xad * ooz + _nj_screen_.cx),
                 cnk_bits(v[1] * _nj_screen_.yad * ooz + _nj_screen_.cy), cnk_bits(ooz), cnk_bits(nv[3]));
        i++;
        if ((i & 1) == 0)
            CNK_FLUSH(a);
        src += 7;
        a += 16;
        n--;
    } while (n != 0);
    if (i & 1)
        CNK_FLUSH(a);
    return near;
}

/* 8C041540: njCnkEasyVertexVND8(light): vertices of x y z, a normal (not used here) and a colour word (the seventh),
   which becomes the fourth word as it is; screen x and y with the game's fmac */
Sint32 njCnkEasyVertexVND8(NJ_CNK_LIGHT_E *light)
{
    Sint32 n = nj_cnk_vlist.count;
    Float *src = nj_cnk_vlist.src;
    Uint32 a = (Uint32)nj_cnk_vlist.dst;
    Sint32 near = 0;
    Sint32 i = 0;
    Float v[4];
    Float zn, ooz;
    CNK_XF_DECL

    CNK_FAST(7, 1, 6)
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
        CNK_PUT4(a, cnk_bits(CNK_FMAC(ooz, v[0] * _nj_screen_.xad, _nj_screen_.cx)),
                 cnk_bits(CNK_FMAC(ooz, v[1] * _nj_screen_.yad, _nj_screen_.cy)), cnk_bits(ooz),
                 ((Uint32 *)src)[6]);
        i++;
        if ((i & 1) == 0)
            CNK_FLUSH(a);
        src += 7;
        a += 16;
        n--;
    } while (n != 0);
    if (i & 1)
        CNK_FLUSH(a);
    return near;
}
