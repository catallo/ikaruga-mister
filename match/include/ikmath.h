/* ikmath.h: angles, points and the screen (match/src/ikmath.c) */
#ifndef IKMATH_H
#define IKMATH_H

#include "sdk.h"

#define RAD_TO_ANG (65536.0f / (2.0f * 3.141592f))     /* radians to Ninja's angles (0x10000 a turn) */

void vec_to_angles(NJS_VECTOR *v, Angle *ax, Angle *ay);
void points_to_angles(NJS_POINT3 *from, NJS_POINT3 *to, Angle *ax, Angle *ay);
void point_to_field(NJS_POINT3 *ps, NJS_POINT2 *out);
void calc_point_rot(NJS_POINT3 *ps, NJS_POINT3 *pd);
void translation_rot(NJS_POINT3 *p);
void polar_point(Float len, Angle ang, NJS_POINT3 *pd);
Sint32 screen_out(NJS_POINT2 *p);
Sint32 calc_screen(NJS_POINT3 *ps, NJS_POINT2 *out);
Sint32 translation_screen(NJS_POINT2 *out);

#endif
