/* fig8_arms.h: the figure-eight controller's work as its arms phase and its spins use it (match/src/fig8_arms.c,
   fig8_spins.c). The controller's own struct is in fig8_boss.h; the offsets here are the same work's. */
#ifndef FIG8_ARMS_H
#define FIG8_ARMS_H

#include "sdk.h"

typedef struct Fig8Ctl {
    Uint8 unk_00[0x14];
    Uint8 spin_stop;                /* +0x14: the spins' stop byte (a spin ends when it is not 0) */
    Uint8 unk_15[3];
    Float spin_offset;              /* +0x18: the spins' offset (their place along their turn) */
    Float spin_decay;               /* +0x1C: the spins' decay */
    Uint8 unk_20[4];
    Float matrix[16];               /* +0x24: the matrix the spins are drawn in */
    Uint16 frame;                   /* +0x64: frames since the arms phase began (up a frame each step) */
    Uint8 unk_66[2];
    Float x, y, z;                  /* +0x68, +0x6C, +0x70: its place (the ring's centre) */
    Uint8 unk_74[0x0C];
    Float angle;                    /* +0x80: the ring's angle: 128 a frame from 0 to 16384 */
    Uint8 unk_84[0x28];
    Uint8 phase;                    /* +0xAC: 0 start, 1 the ring turns, 2 the bursts, then past the end */
    Uint8 side;                     /* +0xAD: a random bit, at the start */
    Uint16 rounds;                  /* +0xAE: the bursts made */
    Uint16 timer;                   /* +0xB0: frames of the bursts (a burst when it is a multiple of 64) */
    Uint8 unk_b2[2];
    Sint32 count;                   /* +0xB4: the arm bolts in a burst (10, 20 or 30 by the setting, +2 a burst) */
    Sint32 unk_b8;                  /* +0xB8: 0 at the start */
    Uint8 unk_bc[4];
    Sint32 aim;                     /* +0xC0: the ring's aim angle (0x8000 once it is set) */
    Uint8 unk_c4[0x30];
    Float start[3];                 /* +0xF4, +0xF8, +0xFC: the place at the start of the ring's turn */
    Float target_x, target_y;       /* +0x100, +0x104: the place the ring turns to (its y at 22.5) */
} Fig8Ctl;

void fig8_arms_step(void *work);    /* 8C0CACF4 */
void fig8_spins(Fig8Ctl *c);        /* 8C0CB238 */

#endif
