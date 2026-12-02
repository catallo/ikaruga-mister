/* fig8_arm_make.h: the making of a figure-eight arm bolt (match/src/fig8_arm_make.c): its task (fig8_arm.h's work) and
   its hit object. Its arguments: the speed (its radius step), the kind (its hit team), its place, its angle and its
   turn (the angle step). */
#ifndef FIG8_ARM_MAKE_H
#define FIG8_ARM_MAKE_H

#include "sdk.h"
#include "fig8_arm.h"

Fig8Arm *fig8_arm_make(Float speed, Uint32 kind, Float *place, Sint32 angle, Sint32 turn); /* 8C0CC384 */

#endif
