/* fig8_spins.c: the figure-eight controller's spins (fig8_arms.h): two a frame at its place, each turning at a random
   angle and a random turn, drawn in its matrix and ended by its stop byte. */
#include "sdk.h"
#include "spin_fx.h"
#include "fig8_arms.h"

extern Uint32 rand16(void);                     /* 8C079530 */

/* 8C0CB238: a spin made at the controller's place: flags 2, its offset and decay, scale 0.025, its stop byte and its
   matrix; the angle is a random one under 0x8000, the turn any random number */
void fig8_spins(Fig8Ctl *c)
{
    Uint32 angle = rand16();
    Uint32 turn = rand16();

    spin_create(2, c->spin_offset, c->spin_decay, 0.025f, c, &c->spin_stop, c->matrix, angle & 0x7FFF, turn);
}
