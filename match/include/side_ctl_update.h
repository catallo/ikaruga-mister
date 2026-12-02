/* side_ctl_update.h: the update of the side controller (the second holding task, made by side_ctl_make: side_ctl.h): the
   ships' capture and release at the end of the last stage's third phase (match/src/side_ctl_update.c). */
#ifndef SIDE_CTL_UPDATE_H
#define SIDE_CTL_UPDATE_H

#include "sdk.h"

/* the controller's work (0x290 bytes, its header before it). It is the layout of side_ctl.h's SideCtl and hold_side.h's
   HoldWork, with the fields this update touches named */
typedef struct SideCtlWork {
    Uint8 state;                    /* +0x00: the update's switch (0 to 6) */
    Sint8 side[2];                  /* +0x01: each side's colour; -1 when the side is off */
    Uint8 spin_stop;                /* +0x03: the spins' stop byte (0 until the capture's glow has grown, 1 from then on) */
    Sint8 port;                     /* +0x04: the sound port of the hum (snd_midi_play 0x106); -1 none */
    Uint8 unk_05;
    Uint16 frame;                   /* +0x06: frames in the state */
    NJS_POINT3 pos[2];              /* +0x08: each side's place */
    Uint8 unk_20[0x98 - 0x20];
    Sint32 progress;                /* +0x98: how far the capture has come (0x7FFF and past: arrived) */
    Uint8 unk_9c[0x152 - 0x9C];
    Uint8 glow_alpha;               /* +0x152: the glow's alpha: up 15 a frame in state 1, down 17 in state 4 */
    Uint8 sparks;                   /* +0x153: 1 while the glows' sparks are made (state 2's end to state 3's end) */
    Uint8 fire[2];                  /* +0x154: each side's fire flag (side_ctl_fire) */
    Uint8 unk_156[2];
    Float glow_scale;               /* +0x158: the first glow's scale: 0.03 up every other frame */
    Float spin_offset;              /* +0x15C: the spins' offset: 1 at the start, 0.125 up every other frame */
    Float spin_decay;               /* +0x160: the spins' decay: 0.0075 at the start, 0.0003125 up */
    Float glow2_scale;              /* +0x164: the second glow's scale: 2.45 at the burst, 0.15 down a frame */
    Sint32 angle[4];                /* +0x168: four rand16 every other frame in state 3 (the sides' angles) */
    Float matrix[4][16];            /* +0x178: each side's two glow matrices */
    Float point[2][3];              /* +0x278: each side's point in the view (side_ctl_place) */
} SideCtlWork;

void side_ctl_update(void *work);   /* 8C0CF994 */

#endif
