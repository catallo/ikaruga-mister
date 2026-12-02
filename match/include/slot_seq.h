/* slot_seq.h: a slot's sequence (match/src/slot_seq.c): one of an object's twelve slots (slot_spread.c) */
#ifndef SLOT_SEQ_H
#define SLOT_SEQ_H

#include "sdk.h"

/* the work of a slot's sequence (0x1C bytes, made by slot_seq_make) */
typedef struct SlotSeq {
    Uint8 *obj;                     /* +0x00: the object it belongs to (its slot's place: 12 bytes at +0x1B4 + 12 * slot) */
    Sint32 offset;                  /* +0x04: the step of the ribbon it makes (ribbon_make) */
    Uint8 slot;                     /* +0x08: its number (0 to 11) */
    Uint8 mode;                     /* +0x09: the team of the ribbon (bit 0: the sprite's kind 7, else 4) */
    Uint8 phase;                    /* +0x0A: 0 set up, 1 counting to the ribbon, 2 fading */
    Uint8 pad_0b;
    Uint16 count;                   /* +0x0C: frames counted in phase 1 */
    Uint8 pad_0e[2];
    Sint32 sprite;                  /* +0x10: the sprite's id (0x10903 while it counts, 0x10900 after the ribbon) */
    Sint32 angle;                   /* +0x14: the sprite's angle (rand16) */
    Float scale;                    /* +0x18: the sprite's scale, and what phase 1 and 2 count down and up */
} SlotSeq;

void slot_seq_update(void *work);           /* 8C0C92C4 */
void slot_seq_draw(void *work);             /* 8C0C919C */
void slot_seq_make(Uint8 *obj, Uint8 slot, Uint8 mode, Sint32 offset);   /* 8C0C93E8 */

#endif
