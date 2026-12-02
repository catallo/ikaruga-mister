/* stage4_rise.h: stage 4's ships rise (match/src/stage4_rise.c): the rise's work (0x150 bytes, list 2) and its routines. */
#ifndef STAGE4_RISE_H
#define STAGE4_RISE_H

#include "sdk.h"

typedef struct StageRise {
    Uint8 state;                    /* +0x00: 0 waits for frame 0x16; 1 and 2 move the ships; 3 counts to 0x3D, then ends */
    Sint8 on[2];                    /* +0x01: each ship on when not negative (play_mode and the start's choice) */
    Uint8 unk_03;
    Uint16 counter;                 /* +0x04: the frames of the state */
    Uint8 unk_06[2];
    Float place[2][3];              /* +0x08: each ship's place, made by FUN_8c0c1884 (and given to the ship at the end) */
    Uint8 unk_20[0x18];             /* +0x20: the helpers' values */
    Uint8 unk_38[0x38];             /* +0x38 .. +0x6F: the helpers' per-ship blocks */
    Sint32 ang70[2][3];             /* +0x70: state 2 turns each ship's first word (+0x70, +0x7C) by 0x40 or -0x40 */
    Sint32 ang88[2][3];             /* +0x88: state 1 turns each ship's first word (+0x88, +0x94); [1][1] is +0x98, the sweep */
    Uint8 unk_a0[0x138 - 0xA0];     /* +0xA0 .. +0x137 */
    Sint32 unk_138;
    Sint32 unk_13C;
    Uint8 unk_140[0x10];
} StageRise;

void stage4_rise(void *work);           /* 8C0C1B18: the rise's update (the states above) */
void stage4_rise_make(void);            /* 8C0C1D7C: the rise's task (draw FUN_8c0c0964), and the start: the ships flagged, play_players_q 3 */

#endif
