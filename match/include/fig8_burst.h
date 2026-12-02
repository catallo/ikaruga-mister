/* fig8_burst.h: the figure-eight controller's second ring phase (match/src/fig8_burst.c, the controller's state 6): its
   place turns to a new one, then rings of arm bolts are thrown, alternating by side. The work is the controller's
   (fig8_ctl.h's), seen here by the fields this phase uses. */
#ifndef FIG8_BURST_H
#define FIG8_BURST_H

#include "sdk.h"

typedef struct Fig8Burst {
    Uint8 unk_00[0x64];
    Uint16 frame;                   /* +0x64: frames in the state (up a frame each step) */
    Uint8 unk_66[2];
    Float x, y, z;                  /* +0x68, +0x6C, +0x70: its place */
    Uint8 unk_74[0x0C];
    Float angle;                    /* +0x80: the turn's angle: up by step a frame to 16384 */
    Uint8 unk_84[0x1C];
    Uint8 phase;                    /* +0xA0: 0 start, 1 wait 60 frames, 2 pick the target, 3 turn, 4 rings, then past the end */
    Uint8 side;                     /* +0xA1: a random bit, at the start */
    Uint16 timer;                   /* +0xA2: frames of the rings (a ring when a multiple of 32) */
    Uint16 rounds;                  /* +0xA4: the rings made (its bit 0 picks the kind and the speed) */
    Uint8 unk_a6[2];
    Sint32 step;                    /* +0xA8: how far the angle turns a frame (0x80 to 0x200) */
    Uint8 unk_ac[0x14];
    Sint32 aim;                     /* +0xC0: the angle to the ships' aim point from its place */
    Uint8 unk_c4[0x30];
    Float start[3];                 /* +0xF4, +0xF8, +0xFC: its place at the start of the turn */
    Float target_x, target_y;       /* +0x100, +0x104: the place it turns to */
} Fig8Burst;

void fig8_burst_step(Fig8Burst *c);     /* 8C0CA928 */

#endif
