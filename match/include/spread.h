/* spread.h: the spread's pieces (match/src/spread.c): a piece is a family C part (part_c_make, list 3) made from a 0x40-byte
   record (SpreadRec, the make's src): its place, its angle and its speed. An emitter (task spread_emit_update, list 3,
   work 0x4C: its state, the record, a counter, an index and a base angle) makes a piece every few counts, 63 in all. */
#ifndef SPREAD_H
#define SPREAD_H

#include "sdk.h"
#include "part.h"

/* a piece's record (0x40 bytes: the make's src); the emitter keeps one in its work at +4 */
typedef struct SpreadRec {
    Float x;                        /* +0x00: the place x (the polar of 50 at the angle) */
    Float y;                        /* +0x04: the place y, times 1.125 */
    Float z;                        /* +0x08: the place z */
    Uint8 unk_0c[4];                /* +0x0C */
    Angle ang;                      /* +0x10: the angle the piece was made at (its speed's direction, plus 0x8000 for the emitter) */
    Uint8 unk_14[4];                /* +0x14 */
    Float vx;                       /* +0x18: the speed x (the polar of -1 at the angle) */
    Float vy;                       /* +0x1C: the speed y */
    Uint8 unk_20[0x38 - 0x20];
    Uint8 side;                     /* +0x38 (the emitter's work +0x3C): 1 when its index mod 6 is 3 or more */
    Uint8 unk_39[0x3F - 0x39];
    Uint8 flag;                     /* +0x3F: when the setting is 0 and this is set, a spawn makes nothing */
} SpreadRec;

/* the emitter's work (0x4C bytes, a task on list 3) */
typedef struct SpreadEmit {
    Uint8 state;                    /* +0x00: 0 waits (its counter to 200), 1 emits, else done */
    Uint8 unk_01[3];
    SpreadRec rec;                  /* +0x04: the record of the next piece (0x40 bytes, copied from the spec) */
    Uint16 counter;                 /* +0x44: counts the wait, then the frames between pieces (24, or 8) */
    Uint16 index;                   /* +0x46: the pieces made so far (the task ends at 63) */
    Sint32 base;                    /* +0x48: the base angle of the pieces; down by 0x1200 a piece, from 0x2800 */
} SpreadEmit;

PartC *spread_piece_make(SpreadRec *src);      /* 8C0C05D8: a piece (part_c_make, extra 8) from the record */
PartC *spread_piece_spawn(SpreadRec *r);       /* 8C0C0628: a piece at the record's angle, unless the setting and its flag say not */
void spread_emit_update(void *work);           /* 8C0C06A8: the emitter's update */
Sint32 spread_emit_make(SpreadRec *spec);      /* 8C0C07F8: makes an emitter (task spread_emit_update, list 3) from the spec; returns 0 */

#endif
