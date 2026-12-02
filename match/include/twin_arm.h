/* twin_arm.h: the twin arms' draw (match/src/twin_arm.c). The work is two angles (X and Z, ints) and two shorts (the
   arms' flags) at +8 and +0xA. */
#ifndef TWIN_ARM_H
#define TWIN_ARM_H

#include "sdk.h"

void twin_arm_draw(void *work);

#endif
