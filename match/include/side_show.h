/* side_show.h: the show a boss side puts on (match/src/side_show.c): a task (list 3, work 0x2C) of 8 states that sends
   pairs of zaps across the field, with falling parts, drops and a row of sways, then ends. boss_side_start makes it. */
#ifndef SIDE_SHOW_H
#define SIDE_SHOW_H

#include "sdk.h"

typedef struct SideShow {
    Uint8 state;                    /* +0x00: the state (0 to 7); a state after 7 only counts */
    Uint8 unk_01[3];
    Float pos;                      /* +0x04: the place the zaps (zap_pair_make: place[1]) and the swing (swing_step) move */
    Float span;                     /* +0x08: the zaps' span (zap_pair_make: place[2]): 128, 100, 90, 30 ... down by 4 or 5 */
    Float speed;                    /* +0x0C: state 4's falling parts' speed (40 from state 3) */
    Float drift;                    /* +0x10: set to 0.35 in state 3, not read here */
    Uint8 dir;                      /* +0x14: 0 or 1: the side the parts fall to; flips at random or by the swing */
    Uint8 dir_b;                    /* +0x15: a copy of dir (state 3), not read here */
    Uint8 turn;                     /* +0x16: state 4's count towards its next turn; the swing clears it */
    Uint8 phase;                    /* +0x17: the part of state 1 (0 to 4): up one every 128 frames */
    Uint8 flip;                     /* +0x18: 0 or 1, flips with each falling part of state 1 */
    Uint8 timer;                    /* +0x19: state 1's frames, a part every fourth */
    Uint16 count;                   /* +0x1A: state 1's parts so far in this phase (12 at most) */
    Uint8 n;                        /* +0x1C: how many times the zaps have come in this state */
    Uint8 unk_1d[3];
    Float dx;                       /* +0x20: state 4's zaps' reach: 5.75 (7.25 when the stage setting is 0) */
    Float scroll;                   /* +0x24: down by the frame's time a frame */
    Uint16 t;                       /* +0x28: the state's frames */
} SideShow;

void side_show_update(SideShow *w);             /* 8C0B10E4 */

#endif
