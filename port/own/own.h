/* own.h: what the port's own library files (port/own, OWNLIB_PLAN.md) share */
#ifndef OWN_H
#define OWN_H
#include "sdk.h"

/* own_matrix.c: the current matrix's 16 floats, column by column, where they are kept */
const Float *own_matrix_cur(void);

/* a * b + c with the product not rounded before the sum, where the arcade's FMAC makes it so and the answer may be
   read back by the game. The decompiled files make it two ways (match/include/nj_cnk.h): fmaf, or, where the port
   draws with its own maths (ika_draw_plain: the MiSTer, whose Cortex-A9 has no instruction for it), the product and
   the sum in double, rounded once more. The same two here, so either build can be compared with its other */
#include <math.h>
extern int ika_draw_plain __attribute__((weak));
static inline Float own_fused(Float a, Float b, Float c)
{
    if (&ika_draw_plain != 0 && ika_draw_plain)
        return (Float)((double)a * (double)b + (double)c);
    return fmaf(a, b, c);
}

#endif
