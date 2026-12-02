/* ribbon.h: a ribbon, a textured strip along points (match/src/ribbon.c) */
#ifndef RIBBON_H
#define RIBBON_H

#include "sdk.h"

void ribbon_draw(void *work);               /* 8C0C890C */
void ribbon_make(Sint32 team, Float *origin, Sint32 step, Float width);   /* 8C0C9074 */

#endif
