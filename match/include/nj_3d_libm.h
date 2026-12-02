/* nj_3d_libm.h: the C library's float routines the game calls (match/src/nj_3d_libm.c, nj_3d_atan.c). The constants
   are the library's own (sh4nlfzn's consts, in the game's image: named in the SDK's names). */
#ifndef NJ_3D_LIBM_H
#define NJ_3D_LIBM_H

#include "sdk.h"

extern Sint32 c_errno;                      /* 8C14B5A0: errno as the game's library sets it (0x44C or 0x44D) */

extern Float _IFNANS, _IFINFS, _NIFINFS;    /* NaN, +inf, -inf */
extern Float _IFZEROS, _NIFZEROS;           /* +0, -0 */
extern Float _IFONES, _NIFONES;             /* 1, -1 */
extern Float _HLFPAIS, _PAIS, _NPAIS;       /* pi / 2, pi, -pi */
extern Float _QUOPAIS;                      /* pi / 4 */
extern Float _NHALFS, _NQUOTS;              /* -1/2, -1/4 */
extern Float atans_c[6];                    /* 8C0D7BD4: atan's polynomial in x * x, the first (the Horner start) to the last */
extern Float atans_k[6];                    /* 8C0D7CEC: atan's constants (the offsets of each reduction; the last is 1/8) */

Float frexpf(Float x, int *e);                          /* 8C074DF4 */
Float in_ldexps(Float x, Sint32 n);                    /* 8C076740: x * 2^n */
Float in_fmods(Float x, Float y, Sint32 *q);           /* 8C07664C: the remainder of x by y, the quotient in *q */

#endif
