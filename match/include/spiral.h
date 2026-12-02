/* spiral.h: the spiral arms (match/src/spiral.c): a work whose place comes from its path (the struct at +0x78) */
#ifndef SPIRAL_H
#define SPIRAL_H

#include "sdk.h"

void spiral_point(void *work);
Sint32 spiral_update(void *work);
void spiral_make(Uint8 side, Uint8 *src, Sint32 angle, Sint16 spin);

#endif
