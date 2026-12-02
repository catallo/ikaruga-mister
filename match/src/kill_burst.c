/* kill_burst.c: the burst of a kill: one big bullet (size by the speed given), then sparks in random directions
   (2 or 4 sprays of 8 within a spread, and 4 sparks all round). */
#include "sdk.h"
#include "bullet.h"
#include "kill_burst.h"

extern Uint32 rand16(void);                              /* 8C079530 */
extern Float rand_f(void);                               /* 8C07954C */
extern void sparks_burst_q(Sint32 kind, NJS_POINT3 *pos, Sint32 base, Uint32 mask, Float s0, Float s1, Float s2, Float s3,
                           Sint32 n);                                  /* 8C08C168: sparks in random directions */

/* 8C090394: a bullet (flags, at pos with vel; its angle and spin at random, size speed * 1..1.05, drag 0.95), then 2
   sprays (4 when flags has 0x40 and its low bits are not 1) of 8 sparks, each from a base angle 0x8000 within mask,
   then 4 sparks all round */
void kill_burst(Float speed, Uint32 flags, NJS_POINT3 *pos, NJS_POINT3 *vel, Sint32 mask)
{
    Float k;
    Sint32 angle, spin;
    Uint8 n, i;

    k = rand_f();
    angle = rand16();
    spin = (Sint32)(rand16() & 0x1FF) - 0x100;
    bullet_create(flags, pos, vel, angle, spin, 0.0f, 0.95f, speed * (k * 0.05f + 1.0f));
    if (((Uint8)flags & 3) == 1 || ((Uint8)flags & 0x40) == 0) {
        n = 2;
    } else {
        n = 4;
    }
    for (i = 0; i < n; i++) {
        sparks_burst_q(4, pos, (Sint32)(mask & rand16()) - (mask >> 1) + 0x8000, 0, 1.2f, 0.4f, 0.175f, 0.025f, 8);
    }
    sparks_burst_q(4, pos, 0, 0xFFFF, 1.2f, 0.75f, 0.175f, 0.025f, 4);
}
