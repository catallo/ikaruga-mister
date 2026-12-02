/* nj_3d_atan.h: the C library's arctangent (match/src/nj_3d_atan.c). atan2f itself is sdk.h's. */
#ifndef NJ_3D_ATAN_H
#define NJ_3D_ATAN_H

#include "sdk.h"

Float app_atans(Float x);                   /* 8C0756E0: x times the arctangent's polynomial in x * x */
Float in_atans(Float x);                    /* 8C076410: the arctangent of x */
Float in_atan2s(Float y, Float x);          /* 8C0765F4: the arctangent of y / x in the quadrant of (x, y) */

#endif
