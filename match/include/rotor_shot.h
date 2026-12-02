/* rotor_shot.h: the rotor's shots (match/src/rotor_shot.c): a task (list 3, work 0x68) made by rotor_shot_make with the
   rotor's angle; it is drawn in the rotor's sub-model matrix, and its update (rotor_shot_update) fires it.
   rotor_shot_burst makes its burst of bullets (bullet_burst_b) and sound. */
#ifndef ROTOR_SHOT_H
#define ROTOR_SHOT_H

#include "sdk.h"
#include "collide.h"
#include "rotor.h"

typedef struct RotorShot {
    Rotor *rotor;                   /* +0x00: the rotor it belongs to */
    Uint8 state;                    /* +0x04: 0 waits for the rotor to open, 1 fires lamps and pieces (0 when made) */
    Uint8 mode;                     /* +0x05: 0 draws the object model (obj_model_draw, 0x40000); else model_draw 0x40001 */
    Uint8 unk_06;                   /* +0x06: 0 when made; mode 1: frames before it ends */
    Uint8 idx;                      /* +0x07: which of the four lamp spots it fires next (0 to 3) */
    Uint16 timer;                   /* +0x08: frames since the last lamp */
    Uint8 pad_0a[2];
    Sint32 angle;                   /* +0x0C: its angle about Y, from the rotor's matrix (rotor_shot_draw) */
    NJS_POINT3 pt_a;                /* +0x10: the first spot: 30 out from the rotor at +0x400 on its angle */
    NJS_POINT3 pt_b;                /* +0x1C: the second, at -0x400 */
    HitObj hit;                     /* +0x28: its hit object (obj_make: team 0x35 or 0x36, hp 0x78, power 1; kind |= 0x182) */
} RotorShot;

void rotor_shot_update(void *work);                 /* 8C0B3CB0 */
void rotor_shot_draw(void *work);                   /* 8C0B3B60 */
void rotor_shot_burst(Float len, RotorShot *w, Float dz);   /* 8C0B3BFC */
void rotor_shot_make(Rotor *rotor, Uint8 side, Sint32 angle);   /* 8C0B4088 */

#endif
