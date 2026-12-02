/* sh4fpu.c: tools/sh4.py's FIPR, FTRV, FSCA and FSRRA, from the bit-exact model (third_party/sh4_fpu). Built by
   sh4.py into tools/build/libsh4fpu.so. Each takes the FPSCR as it is: its RM and DN bits choose the rounding and
   the denormal handling; the trap enables are masked (the game runs with none set) and the FPSCR is not changed
   (the harness does not model the flag bits). Values are IEEE-754 bit patterns. */
#include <stdint.h>
#include "../third_party/sh4_fpu/sh4_fpu_approx.h"

#define NO_ENABLES(f) ((uint32_t)(f) & ~(0x1fu << 7))

uint32_t h_fipr(const uint32_t *fvm, const uint32_t *fvn, uint32_t fpscr, uint32_t old)
{
    uint32_t f = NO_ENABLES(fpscr), r = old;
    sh4_fipr_ex(fvm, fvn, &f, &r);
    return r;
}

void h_ftrv(const uint32_t *xmtrx, uint32_t *fv, uint32_t fpscr)
{
    uint32_t f = NO_ENABLES(fpscr);
    sh4_ftrv_ex(xmtrx, fv, &f);
}

void h_fsca(uint32_t fpul, uint32_t fpscr, uint32_t *s, uint32_t *c)
{
    uint32_t f = NO_ENABLES(fpscr);
    sh4_fsca_ex(fpul, &f, s, c);
}

uint32_t h_fsrra(uint32_t x, uint32_t fpscr)
{
    uint32_t f = NO_ENABLES(fpscr), r = x;
    sh4_fsrra_ex(x, &f, &r);
    return r;
}
