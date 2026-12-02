/* beam_gun.h: a gun on the ground that fires a beam (match/src/beam_gun.c): it drifts down with the stage; once it is
   above its stop height it fires a beam (lbeam_make) from its fire point, and when it is below 0 and drawn it ends.
   Made by a task (beam_gun_update, draw beam_gun_draw, work 0x7C, list 3). */
#ifndef BEAM_GUN_H
#define BEAM_GUN_H

#include "sdk.h"
#include "collide.h"

/* a beam gun's work: 0x7C bytes, with its task header before it */
typedef struct BeamGun {
    Uint8 model;                    /* +0x00: the model draw's result (beam_gun_draw); 0 when drawn */
    Uint8 pad_01[3];
    NJS_POINT3 pos;                 /* +0x04: its place (y drifts down a frame) */
    Uint8 pad_10[0x10];
    Sint32 angle;                   /* +0x20: its turn about Y (and its fire point's about Z) */
    Uint8 pad_24[4];
    HitObj hit;                     /* +0x28: its hit object (made by part_make); its team at +0x2A */
    Uint8 state;                    /* +0x68: 0 until its height is past its stop; 1 fires the beam; 2 then waits */
    Uint8 beam;                     /* +0x69: zeroed when the beam fires (lbeam_make's flag) */
    Uint8 timer;                    /* +0x6A: 0 when it is made: a beam fired with it 0 has no sound after it */
    Uint8 snd;                      /* +0x6B: counts down after the beam; the sound plays at 0 */
    NJS_POINT3 fire;                /* +0x6C: the point the beam fires from */
    Float stop;                     /* +0x78: the height (y) it starts firing at */
} BeamGun;

void beam_gun_draw(void *work);                 /* 8C0B0330 */
void beam_gun_update(void *work);               /* 8C0B03D0 */

#endif
