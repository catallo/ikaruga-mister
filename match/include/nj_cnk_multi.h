/* nj_cnk_multi.h: what the multi-light Easy chunk model's files share (match/src/nj_cnk_m*.c): the light set the vertex
   routines sum, the depth queue's state, fsrra, and the routines' prototypes. */
#ifndef NJ_CNK_MULTI_H
#define NJ_CNK_MULTI_H

#include "nj_cnk.h"

/* X = 1 / sqrt(X) in place (the instruction's form: the SH-4 compiler's fsrra changes its operand) */
#ifdef __MWERKS__
#define CNK_FSRRA(X) fsrra(X)
#else
#define CNK_FSRRA(X) ((X) = cnk_plain() ? 1.0f / sqrtf(X) : ika_fsrra(X))     /* (nj_cnk.h: ika_draw_plain) */
#endif

/* the Easy multi-light set (nj_light.c: 8C130A00, 48 words): the flags at 0x50 (3 bits a light: on, point, last), and light
   i's record at 0x60 + 0x20 * i: its direction or position in view space (3 floats), the near and far squared distances
   (a point's), its colour (3 floats) */
extern Uint32 nj_mat_a[48];

/* the depth queue (8C11EFA8): the view depth where it starts to fade and where the fade is complete, 1 / the difference,
   and whether the model being drawn reaches into it (njCnkEasyMultiDrawModel sets this) */
typedef struct {
    Float near_z;
    Float far_z;
    Float scale;
    Sint32 on;
} NJ_CNK_DQ;
extern NJ_CNK_DQ nj_cnk_dq;

/* the multi-light sum for the view-space point P (4 floats) and normal N (4 floats, the fourth 0): the colour C (3 floats)
   the lights add. The flags word is walked three bits a light (on, point, last); a direction light adds its colour times
   minus the dot with N when that is below 0; a point light, when N points to it and it is within its near distance,
   adds its colour times the dot with N over the distance, divided by the distance squared once more beyond the far
   distance. It stops after the last light (the flags word turns around as the game's does). The listing makes both range
   tests on the squared distance and takes the reciprocal square root of a copy of it; here the tests come first and the
   root is then taken of the squared distance itself, so that no copy depends on our compiler's fsrra leaving its
   operand alone. */
#define CNK_MLIGHT(P, N, C) { \
    Uint32 f_ = nj_mat_a[20]; \
    Float *l_ = (Float *)((Uint8 *)nj_mat_a + 0x60); \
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

/* the depth queue's fade of a view depth ZN: 1.0 up to the near distance, 0.0 from the far one, between them 1 less the
   way across */
#define CNK_DQ_FADE(ZN, F) { \
    if (!((ZN) > nj_cnk_dq.near_z)) \
        (F) = 1.0f; \
    else if (!(nj_cnk_dq.far_z > (ZN))) \
        (F) = 0.0f; \
    else \
        (F) = 1.0f - ((ZN) - nj_cnk_dq.near_z) * nj_cnk_dq.scale; \
}

/* the outcode of a screen entry V into C: behind the viewer (its 1/zn below 0) which side of the screen's middle, else which
   of the 640 by 480 screen's edges it is past (1 left, 2 right, 4 above, 8 below) */
#define OUTCODE(C, V) { \
    if (0.0f <= (V)[2]) { \
        (C) = (V)[0] < 0.0f; \
        if (640.0f < (V)[0]) (C) |= 2; \
        if ((V)[1] < 0.0f) (C) |= 4; \
        if (480.0f < (V)[1]) (C) |= 8; \
    } else { \
        if ((V)[0] <= 0.0f) (C) = 2; else (C) = 1; \
        if ((V)[1] <= 0.0f) (C) |= 8; else (C) |= 4; \
    } \
}

/* the multi-light vertex routines (nj_cnk_mvertex.c): the list's state (count, vertices, the buffer and its store-queue
   address) and the screen (x and y scale, centre) */
Sint32 njCnkEasyMultiVertexVN(Float f4, Float f5, Float f6, Float f7, NJ_CNK_VLIST *list, Float *screen);
Sint32 njCnkEasyMultiVertexVND8(Float f4, Float f5, Float f6, Float f7, NJ_CNK_VLIST *list, Float *screen);
Sint32 njCnkEasyMultiVertexVNDepthQueue(Float f4, Float f5, Float f6, Float f7, NJ_CNK_VLIST *list, Float *screen);
Sint32 njCnkEasyMultiVertexVND8DepthQueue(Float f4, Float f5, Float f6, Float f7, NJ_CNK_VLIST *list, Float *screen);
Sint32 njCnkEasyMultiVertexVNNF(Float f4, Float f5, Float f6, Float f7, NJ_CNK_VLIST *list, Sint32 head, Float *screen);
Sint32 njCnkEasyMultiVertexVNNFDepthQueue(Float f4, Float f5, Float f6, Float f7, NJ_CNK_VLIST *list, Sint32 head,
                                          Float *screen);

/* the strips (nj_cnk_mpoly.c, nj_cnk_mtex.c): the material's colour factors (fr4 to fr7, and fr8 to fr10 for the plain, the u
   and v scale for the textured ones), the strips, the buffer, the flags and the store-queue address; each returns the next
   block */
Uint32 *njCnkEasyMultiPolygon(Float m0, Float m1, Float m2, Float m3, Float o0, Float o1, Float o2, Sint16 *p, Float *vbuf,
                              Sint32 flags, Uint32 *out);
Uint32 *njCnkEasyMultiPolygonClip(Float m0, Float m1, Float m2, Float m3, Float o0, Float o1, Float o2, Sint16 *p, Float *vbuf,
                                  Sint32 flags, Uint32 *out);
Uint32 *njCnkEasyMultiTexture(Float m0, Float m1, Float m2, Float m3, Float scale, Sint16 *p, Float *vbuf, Sint32 flags,
                              Uint32 *out);
Uint32 *njCnkEasyMultiTextureClip(Float m0, Float m1, Float m2, Float m3, Float scale, Sint16 *p, Float *vbuf, Sint32 flags,
                                  Uint32 *out);

/* the vertex list, the polygon list and the model draw (nj_cnk_mvlist.c, nj_cnk_mplist.c) */
Sint32 njCnkEasyMultiVlist(Sint16 *list, Float *vbuf);
void njCnkEasyMultiPlist(Sint16 *p, Sint32 near, Float *vbuf);
Sint32 njCnkEasyMultiDrawModel(NJS_CNK_MODEL *model);

#endif
