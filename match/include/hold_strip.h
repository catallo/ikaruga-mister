/* hold_strip.h: the strip a side of the holding task makes (match/src/hold_strip.c): its task on list 2 (work 0x3C4,
   update hold_strip_update, draw strip_3d_draw), with its colour, flags, place and angle, and its first quad. */
#ifndef HOLD_STRIP_H
#define HOLD_STRIP_H

#include "sdk.h"

void hold_strip_make(Float a, Uint32 colour, Uint32 flags, Float *pos, Sint32 angle);  /* 8C0CEF98 */

#endif
