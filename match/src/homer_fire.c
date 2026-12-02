/* homer_fire.c: a homing shot fired from a place (homer_fire.h): homer.c's homer_create with no owner, flags 0x11 and
   a base speed of 2. */
#include "sdk.h"
#include "homer.h"
#include "homer_fire.h"

/* 8C0CA344: fires a homing shot of team at pos, at the speed (fr4) and angle, toward target (or none, 0). Returns it, or 0 */
Homer *homer_fire(Float speed, Uint32 team, NJS_POINT3 *pos, Sint32 ang, Float *target)
{
    return homer_create(speed, 2.0f, 0, 0x11, team, pos, ang, target);
}
