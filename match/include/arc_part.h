/* arc_part.h: an arc part, a family B part (part.h) whose place moves round a centre on an arc (match/src/arc_part.c).
   Its extra room (0x30 bytes, after the 0x7C work) holds its centre, its radius, its two angles and its turn rate */
#ifndef ARC_PART_H
#define ARC_PART_H

#include "sdk.h"
#include "part.h"

typedef struct ArcExtra {
    Uint8 kind;                     /* +0x00: the record's byte +0x3F (2 makes the part's flags bit 2 set) */
    Uint8 unk_01;
    Uint16 timer;                   /* +0x02: the update's count */
    Float cx;                       /* +0x04: the centre's x (the record's float +0x00) */
    Float cy;                       /* +0x08: its y (the record's float +0x04) */
    Float cz;                       /* +0x0C: its z (the record's float +0x08) */
    Float rad;                      /* +0x10: the radius's base (the record's float +0x18) */
    Uint8 unk_14[4];
    Sint32 b;                       /* +0x18: the angle of the radius, turned 0x180 a frame (0) */
    Sint32 a;                       /* +0x1C: the angle of the place: the record's bytes +0x39 and +0x3A (0x39 high) */
    Sint16 rate;                    /* +0x20: the record's bytes +0x3B, +0x3C (negated when +0x3D is not 0) */
    Uint8 unk_22[6];
    Float speed;                    /* +0x28: the update's speed (0) */
    Float drop;                     /* +0x2C: -0.1 at making */
} ArcExtra;

void arc_place(PartB *b, Float r);
PartB *arc_make(Uint8 *src);
Sint32 turned_shot_step(void *work);
Sint32 arc_part_step(void *work);

#endif
