/* boss2_swing_ctl.h: the second boss's swing controller (match/src/boss2_swing_ctl.c): a task (list 3, work 0xD8,
   no draw) that makes two spiral shots (boss2_shot_make) and, when they have flown, eleven swings (boss2_swing_make)
   in two batches of alternating side, then ends. Made by boss2_swing_ctl_make. */
#ifndef BOSS2_SWING_CTL_H
#define BOSS2_SWING_CTL_H

#include "sdk.h"
#include "boss2_shot.h"

typedef struct Boss2SwingCtl {
    Uint8 state;                    /* +0x00: 0 makes the shots, 1 waits for them, 2 makes the swings, then ends */
    Uint8 batches;                  /* +0x01: the swing batches made (state 1 clears it) */
    Uint8 count;                    /* +0x02: state 2 counts frames up to 70, then a batch */
    Uint8 unk_03;
    Uint16 frame;                   /* +0x04: the frames since it was made (ends at 0x73B) */
    Uint8 unk_06[2];
    Uint8 swing[0x40];              /* +0x08: the swing's spec (boss2_swing_make): x +0x18 (set per swing), side +0x38, angle +0x39 */
    Sint32 left_a;                  /* +0x48: the frames the first shot may be remade */
    Sint32 left_b;                  /* +0x4C: the same for the second */
    Boss2Shot *shot_a;              /* +0x50: the first shot (0 none) */
    Boss2Shot *shot_b;              /* +0x54: the second shot */
    Uint8 shot_spec[2][0x40];       /* +0x58: the two shots' specs (boss2_shot_make) */
} Boss2SwingCtl;

void boss2_swing_ctl_update(void *work);            /* 8C0AAC8C */
void boss2_swing_ctl_make(void);                    /* 8C0AAE58 */

#endif
