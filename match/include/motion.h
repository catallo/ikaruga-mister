/* motion.h: stepping through a model's motion (match/src/motion.c) */
#ifndef MOTION_H
#define MOTION_H

#include "sdk.h"

Float motion_last(Uint32 id, Sint32 n);
Sint32 motion_step(Uint8 flags, Uint32 id, Sint32 n, Float *frame, Float step);

#endif
