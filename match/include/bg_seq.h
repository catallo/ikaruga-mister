/* bg_seq.h: the background sequence (match/src/bg_seq.c): a task (list 0, work 0x20) that runs the stage's
   scripted background from the stage position: tweens the view's turns, starts the sweep bar, and scrolls the
   two strip sets of its models */
#ifndef BG_SEQ_H
#define BG_SEQ_H

#include "sdk.h"

/* a background sequence's work: 0x20 bytes after the task header (bg_seq_create) */
typedef struct BgSeq {
    Uint8 state;                    /* +0x00: 0 until the stage position passes 2300; 5 ends the task */
    Uint8 speed;                    /* +0x01: 2 when made: the v step of the second strip set (cnk_strips_scroll) */
    Uint8 unk_02[2];
    Float unk_04;                   /* +0x04: 1.0 when made (not read here) */
    Uint16 timer;                   /* +0x08: frames in the state */
    Uint8 unk_0a[2];
    Float x;                        /* +0x0C: -2000 when made; up by 1 a frame from state 3 while below -1500 */
    Sint32 rot_x;                   /* +0x10: -6144 when made, tweened to 0 (state 1): the turn about X */
    Sint32 rot_y;                   /* +0x14: 0 when made, tweened by state 2: the turn about Y */
    CnkStrips *strips_a;            /* +0x18: the first model's strips (cnk_strips_open), scrolled by 1 */
    CnkStrips *strips_b;            /* +0x1C: the second model's strips, scrolled by speed */
} BgSeq;

void bg_seq_update(void *work);
void bg_seq_draw(void *work);
void bg_seq_end(void *work);
void bg_seq_create(void);
void bg_seq_start(void);

#endif
