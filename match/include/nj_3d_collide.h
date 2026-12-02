/* nj_3d_collide.h: Ninja's sphere test (match/src/nj_3d_collide.c). The sphere is Sega's NJS_SPHERE (NjCollision.h:
   the centre c and the radius r). */
#ifndef NJ_3D_COLLIDE_H
#define NJ_3D_COLLIDE_H

#include "sdk.h"

Sint32 njCollisionCheckSS(const NJS_SPHERE *a, const NJS_SPHERE *b);     /* 8C055338 */

#endif
