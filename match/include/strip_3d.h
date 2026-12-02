/* strip_3d.h: a strip of textured quads in the 3D scene (match/src/strip_3d.c): the draw of the task at 8C0CE8F0 (work 0x3C4,
   list 2): its count at +4 (quads, up to 16, drawn as two corners each) and its vertices from +0xB0. */
#ifndef STRIP_3D_H
#define STRIP_3D_H

#include "sdk.h"

void strip_3d_draw(void *work);             /* 8C0CE85C: the strip drawn when its count is above 1 */

#endif
