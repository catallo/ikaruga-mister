/* nj_3d_view.h: Ninja's view set-up (match/src/nj_3d_view.c). */
#ifndef NJ_3D_VIEW_H
#define NJ_3D_VIEW_H

#include "sdk.h"

Float njTan(Angle n);                       /* 8C05C1A8 */
void njSetPerspective(Angle ang);           /* 8C05ACC0 */
void njControl3D(Uint32 flag);              /* 8C055B60 */

#endif
