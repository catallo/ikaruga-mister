/* nj_3d_vec.h: Ninja's matrix-times-point and matrix-times-vector routines (match/src/nj_3d_vec.c). */
#ifndef NJ_3D_VEC_H
#define NJ_3D_VEC_H

#include "sdk.h"

void njCalcPoint(NJS_MATRIX *m, NJS_POINT3 *ps, NJS_POINT3 *pd);    /* 8C03C588 */
void njCalcVector(NJS_MATRIX *m, NJS_VECTOR *vs, NJS_VECTOR *vd);   /* 8C03C664 */
void njGetTranslation(NJS_MATRIX *m, NJS_POINT3 *p);                /* 8C0577A8 */

#endif
