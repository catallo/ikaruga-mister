/* spark_part.h: the sparks of a burst (match/src/spark_part.c): family B parts (part.h) with a 2-byte room after
   their work, flying out sideways from a place and falling, and the turned shot that goes round on an orbit. */
#ifndef SPARK_PART_H
#define SPARK_PART_H

#include "sdk.h"
#include "part.h"

/* the room after a turned shot's work (0x30 bytes; part_b_shot_make), set from its record */
typedef struct ShotExtra {
    Uint32 unk_00;
    NJS_POINT3 home;                /* +0x04: its place when made (the record's x, y, z): the centre of its orbit */
    Float r_base;                   /* +0x10: its speed + 40: the orbit's radius base */
    Float speed;                    /* +0x14: its speed (the record's +0x18) */
    Sint32 turn_a;                  /* +0x18: its angle, up by 0x180 a frame (8C0A867C) */
    Uint32 a1c;                     /* +0x1C: the record's bytes 0x39 and 0x3A: the second angle */
    Sint16 a20;                     /* +0x20: the record's bytes 0x3B and 0x3C, negated when 0x3D is set */
    Uint8 unk_22[2];
    Sint32 unk_24;                  /* +0x24: 0 */
    Uint8 unk_28[8];
} ShotExtra;

Sint32 spark_step(void *work);
PartB *spark_make(Uint8 flags, Float y, Float x, Float vx);
void spark_side_make(Uint8 side, Uint8 flags, Float y);
PartB *spark_rec_make(Uint8 *rec);
void part_b_turned_draw(void *work);
PartB *part_b_shot_make(Uint8 *src);

#endif
