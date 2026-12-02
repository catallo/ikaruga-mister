/* bar_quad.h: the stage bar's quads and their draw (match/src/bar_quad.c). The bar's work is stage_bar.h's
   StageBar (this file reads it by offsets, so as not to depend on it). */
#ifndef BAR_QUAD_H
#define BAR_QUAD_H

#include "sdk.h"

void bar_quad_set(NJS_POLYGON_VTX *q, Uint32 colour, Uint16 from, Uint16 to);
void stage_bar_draw(void *work);

#endif
