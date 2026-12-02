/* nj_cnk_simple_txm.h: the Simple textured strip blocks (match/src/nj_cnk_simple_tex*.c); the words are in nj_cnk_simple_tex.c */
#ifndef NJ_CNK_SIMPLE_TXM_H
#define NJ_CNK_SIMPLE_TXM_H

#include "nj_cnk_simple.h"

/* the entry e as a block under header H at store-queue address A with u, v, and words 6 and 7 W6, W7; A moves on */
#define TXBLOCK(A, E, H, U, V, W6, W7) { \
    volatile Uint32 *x_ = SQ_PTR(A); \
    x_[0] = (H); x_[1] = cnk_bits((E)[1]); x_[2] = cnk_bits((E)[2]); x_[3] = cnk_bits((E)[3]); \
    x_[4] = cnk_bits(U); x_[5] = cnk_bits(V); x_[6] = (W6); x_[7] = (W7); \
    SQ_SEND(x_); \
    (A) += 32; \
}

/* the lit words: the intensity (negated when N) plus the ambient, at least the ambient; the specular (negated when N) */
#define TXLIT(A, E, H, U, V, AMB, N) { \
    Float w_ = ((N) ? -(E)[4] : (E)[4]) + (AMB); \
    if ((AMB) > w_) \
        w_ = (AMB); \
    TXBLOCK(A, E, H, U, V, cnk_bits(w_), cnk_bits((N) ? -(E)[5] : (E)[5])); \
}

#endif
