/* bounce.h: the bouncing parts and their controller task (match/src/bounce.c): a controller (task on list 3, work
   0x50) waits until its height is -46, then every 128 frames makes a set of bouncing parts from one side or both,
   nine sets in all, and ends. */
#ifndef BOUNCE_H
#define BOUNCE_H

#include "sdk.h"

/* the controller's work, 0x50 bytes after the task header */
typedef struct BounceTask {
    Uint8 state;                    /* +0x00: 0 until its height is -46 (then 1: running); 2 and more: nothing done */
    Uint8 phase;                    /* +0x01: the sets made so far (0 to 8): odd phases make a set, the task ends at 9 */
    Uint8 side;                     /* +0x02: the side of the last set (rand16 & 1), flipped for the second half */
    Uint8 unk_03;
    Uint16 count;                   /* +0x04: the frames run, counted from 0 (a set each 128) */
    Uint16 unk_06;
    Float y;                        /* +0x08: its height, moved by vy each frame */
    Float vy;                       /* +0x0C: copied from the caller's +0x18 */
    Uint32 wave[14];                /* +0x10: 8C0A76DC's work: +0x14 (wave[1]) the span, 75 at the start; wave[4] 0x8000;
                                       wave[7] -0.1 */
    Uint8 unk_48;                   /* +0x48: 0, then 2 or 1 (by phase & 3) */
} BounceTask;

void bounce_part_make(Sint32 side, Uint8 flag, Float along);
void bounce_task_update(void *work);
void bounce_task_start(Float *src);
void *spin_piece_make(void *spec);                 /* 8C0A7BD0 */

#endif
