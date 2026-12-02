/* homer_fire.h: a homing shot fired from a place (match/src/homer_fire.c): homer_create with owner 0, flags 0x11 and a base of 2. */
#ifndef HOMER_FIRE_H
#define HOMER_FIRE_H

#include "sdk.h"
#include "homer.h"

Homer *homer_fire(Float speed, Uint32 team, NJS_POINT3 *pos, Sint32 ang, Float *target);

#endif
