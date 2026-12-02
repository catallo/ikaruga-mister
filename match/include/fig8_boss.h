/* fig8_boss.h: the figure-eight controller (match/src/fig8_boss.c): its task's work (0x4608 bytes, its task header
   (0x18) before it). It sways on a sine and a cosine of its angle, and fires its sparks from each side in turn. */
#ifndef FIG8_BOSS_H
#define FIG8_BOSS_H

#include "sdk.h"
#include "model.h"

typedef struct Fig8Boss {
    Uint8 unk_00;
    Uint8 state;                    /* +0x01: 0 start, 1 wait for 60 frames, 2 fires its sparks by side, then past the end */
    Uint8 pad_02[2];
    Uint8 flag_04;                  /* +0x04: set at the end of the wait: its fans are made at timer 0x180 */
    Uint8 pad_05[7];
    Uint16 timer;                   /* +0x0C: frames since the start (or since the wait, or the last fire) */
    Uint8 pad_0e[2];
    Sint32 angle;                   /* +0x10: its angle: 0x80 a frame (njSin of it, njCos of twice it) */
    Float x, y;                     /* +0x14, +0x18: its place: speed times the sine, and the cosine + 35 */
    Uint8 pad_1c[0x10];
    Float move_x, move_y;           /* +0x2C, +0x30: how far it moved in the frame (the place before, then the step) */
    Uint8 pad_34[0xF8];
    Float speed;                    /* +0x12C: its speed, up to 2.5 by 0.0125 a frame */
    Uint8 pad_130[0x0C];
    Uint8 done[2];                  /* +0x13C: one for each side: 1 once its spark is made */
    Uint8 pad_13e[2];
    Float place[2][3];              /* +0x140: each side's place (where its spark starts) */
    Uint8 side;                     /* +0x158: the side to fire from next (0 or 1) */
    Uint8 pad_159;
    Uint16 count;                   /* +0x15A: frames since the last fire (the fire is when it equals gap) */
    Uint16 gap;                     /* +0x15C: the frames between fires */
    Uint8 pad_15e[0x266];
    Uint16 unk_3c4;                 /* +0x3C4: its flags (bits 0x82 cleared at the end of the wait) */
    Uint8 pad_3c6[0x3E];
    Uint16 unk_404;                 /* +0x404: flags, as unk_3c4 */
    Uint8 pad_406[0x1FE];
    ModelNode *nodes;               /* +0x604: its model's nodes (model_nodes_open 0x20000 ...) */
    Uint8 pad_608[0x4608 - 0x608];
} Fig8Boss;

void fig8_step(Fig8Boss *w);        /* 8C0C66FC */
void fig8_end(void *work);          /* 8C0C7E90 */

#endif
