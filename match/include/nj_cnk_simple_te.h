/* nj_cnk_simple_te.h: what the Simple environment-mapped texture strip files share (nj_cnk_simple_te*.c): the uv scroll
   (8C0DA498, 8C0DA49C), the block of a vertex entry, its texture coordinates from the entry's rotated normal (words 6
   and 7: with the scroll the locals su and sv, the scroll plus 0.5), and the near-clip routine's prototype. */
#ifndef NJ_CNK_SIMPLE_TE_H
#define NJ_CNK_SIMPLE_TE_H

#include "nj_cnk_simple.h"

extern Float _nj_uv_scroll_u_;              /* 8C0DA498 */
extern Float _nj_uv_scroll_v_;              /* 8C0DA49C */

/* the block of the entry E: header H, u and v as U and V */
#define TEBLOCK(A, E, H, U, V, AMB) { \
    volatile Uint32 *x_ = SQ_PTR(A); \
    Float w_ = (E)[4] + (AMB); \
    if ((AMB) > w_) \
        w_ = (AMB); \
    x_[0] = (H); x_[1] = cnk_bits((E)[1]); x_[2] = cnk_bits((E)[2]); x_[3] = cnk_bits((E)[3]); \
    x_[4] = cnk_bits(U); x_[5] = cnk_bits(V); \
    x_[6] = cnk_bits(w_); x_[7] = cnk_bits((E)[5]); \
    SQ_SEND(x_); \
    (A) += 32; \
}

/* the same for the back of a triangle (the double-sided routines): the lighting is the ambient less the entry's intensity
   (at least the ambient) and the specular is negated */
#define TEBLOCKB(A, E, H, U, V, AMB) { \
    volatile Uint32 *x_ = SQ_PTR(A); \
    Float w_ = (AMB) - (E)[4]; \
    if ((AMB) > w_) \
        w_ = (AMB); \
    x_[0] = (H); x_[1] = cnk_bits((E)[1]); x_[2] = cnk_bits((E)[2]); x_[3] = cnk_bits((E)[3]); \
    x_[4] = cnk_bits(U); x_[5] = cnk_bits(V); \
    x_[6] = cnk_bits(w_); x_[7] = cnk_bits(-(E)[5]); \
    SQ_SEND(x_); \
    (A) += 32; \
}

#define TEU(E, SC) ((SC) ? CNK_FMAC(0.5f, (E)[6], su) : (E)[6] * 0.5f + 0.5f)
#define TEV(E, SC) ((SC) ? CNK_FMAC(0.5f, (E)[7], sv) : (E)[7] * 0.5f + 0.5f)

/* 8C0542C8: the triangle (a, b, c) cut by the near plane, with the ambient and the triangle's winding sign */
Uint32 *njCnkSimpleTextureEnvNearClip(Float ambient, Float sign, Float *a, Float *b, Float *c, Uint32 *out);

#endif
