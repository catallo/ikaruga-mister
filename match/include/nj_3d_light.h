/* nj_3d_light.h: the multi-light sets' setters (match/src/nj_3d_light.c) and the sets (nj_light.c's nj_mat_a, nj_mat_b). */
#ifndef NJ_3D_LIGHT_H
#define NJ_3D_LIGHT_H

#include "sdk.h"

extern Uint32 nj_mat_a[48];         /* 8C130A00: the Easy multi-light set */
extern Uint32 nj_mat_b[48];         /* 8C130B20: the Simple multi-light set */

void njCnkSetEasyMultiLightPoint(Int light, Float x, Float y, Float z);      /* 8C03DA0C */
void njCnkSetEasyMultiLightRange(Int light, Float nrange, Float frange);     /* 8C03DA3E */
void njCnkSetSimpleMultiLightPoint(Int light, Float x, Float y, Float z);   /* 8C043DD4 */
void njCnkSetSimpleMultiLightRange(Int light, Float nrange, Float frange);  /* 8C043E06 */

#endif
