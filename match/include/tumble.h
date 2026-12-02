/* tumble.h: the tumbling parts (match/src/tumble.c). A tumble task (0x48 bytes, list 3) is made from a 0x40-byte spec by
   tumble_task_make; after 300 frames it makes pairs of family C parts (tumble_part_make, from its record: the spec at its
   +4) at x -3.5 and +3.5 every 6 frames, 18 times, and ends. A part (TumblePart) turns and drifts sideways, then falls. */
#ifndef TUMBLE_H
#define TUMBLE_H

#include "sdk.h"
#include "part.h"

/* a tumble task's work (0x48 bytes): its state, count and bit, then the spec it was made from (copied at +4, 0x40 bytes;
   the part's record is at +4: its place x, and the part's side and count at +0x39 and +0x3A of it) */
typedef struct TumbleTask {
    Uint8 state;                    /* +0x00: 0 waits its timer (past 300 frames), 1 makes its parts, then ends */
    Uint8 count;                    /* +0x01: 0x14 at its making, down to 10 (every other step) */
    Uint8 bit;                      /* +0x02: the bit each pair's side is chosen from (rand16, or its inverse) */
    Uint8 unk_03;
    Float x;                        /* +0x04: its place x (the spec's first float, the part's record) */
    Uint8 unk_08[0x34];             /* +0x08 to +0x3B: the rest of the spec */
    Uint8 part_bit;                 /* +0x3C: the side bit of the part being made (the record's +0x38) */
    Uint8 part_side;                /* +0x3D: the record's side byte (+0x39): 0 for the first part of a pair, else 1 */
    Uint8 part_count;               /* +0x3E: the record's count (+0x3A): the count, as set from +1 */
    Uint8 unk_3f;
    Uint8 unk_40[4];                /* +0x40 to +0x43 */
    Uint16 timer;                   /* +0x44: the frames to wait in state 0; in state 1 the frames to the next pair */
    Uint16 frame;                   /* +0x46: the pairs' counter, up by 2 each pair (ends at 0x24) */
} TumbleTask;

/* a tumble part's extra (0x10 bytes past its work, +0x74 of a family C part) */
typedef struct TumbleExtra {
    Uint8 side;                     /* +0x00: the record's side byte: 1 turns it and drifts it the other way */
    Uint8 unk_01;
    Uint16 counter;                 /* +0x02: frames into the current phase */
    Uint8 count;                    /* +0x04: the record's count: the length of the waits (state 0 and 2) */
    Uint8 unk_05[3];
    Float drift;                    /* +0x08: 8 over count: its sideways speed, given when state 1 ends */
    Float fall;                     /* +0x0C: -7 over count: its speed down, given when state 3 ends */
} TumbleExtra;

Sint32 tumble_part_step(void *work);           /* 8C0C00A8 */
PartC *tumble_part_make(Uint8 *rec);           /* 8C0C022C */
void tumble_task_update(void *work);           /* 8C0C02B4 */
Sint32 tumble_task_make(Uint8 *spec);          /* 8C0C0414 */

#endif
