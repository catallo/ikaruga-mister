/* spark_stream.h: the streams of sparks (match/src/spark_stream.c): an emitter task (list 3, work 0x54, no draw) that makes
   parts (part_a_make, with 12 bytes of room: a PartA whose step is spark_stream_part_step) and a rising spark (spark_rise_make)
   with each, in batches. spark_stream_make is its record's maker. */
#ifndef SPARK_STREAM_H
#define SPARK_STREAM_H

#include "sdk.h"
#include "part.h"

/* the part's init record (0x3C bytes): the first two floats are the part's speed (set by each batch); the kind byte at +0x38
   is the spark's kind; the rest is zero (-0.5 at +0x1C). spark_stream_part passes it to part_a_make as its source. */
typedef struct SprayInit {
    Float speed[2];                 /* +0x00: the speed x and y the part flies at (set by spark_stream_update) */
    Float unk_08[2];                /* +0x08 */
    Float unk_10[2];                /* +0x10 */
    Float unk_18;                   /* +0x18: 0 */
    Float unk_1c;                   /* +0x1C: -0.5 */
    Float unk_20;                   /* +0x20: 0 */
    Uint8 unk_24[0x14];             /* +0x24 */
    Uint8 kind;                     /* +0x38: the spark's kind (spark_rise_make) */
    Uint8 unk_39[3];
} SprayInit;

/* the emitter's work (0x54 bytes) */
typedef struct SprayEm {
    Uint8 mode;                     /* +0x00: 0 random speeds (the aim at a ship every 8th batch), 1 turning ones, else no speed */
    Uint8 unk_01;
    Uint16 n;                       /* +0x02: the frames run, up by one each frame */
    Uint16 limit;                   /* +0x04: the record's float at +0x18, as a short: the frames to run */
    Uint8 frame;                    /* +0x06: frames since the last batch */
    Uint8 spread_b;                 /* +0x07: the low count: the count goes down to it */
    Uint8 count;                    /* +0x08: the parts in a batch */
    Uint8 unk_09;
    Uint8 batch;                    /* +0x0A: batches made */
    Uint8 unk_0b;
    Sint32 angle;                   /* +0x0C: the turn angle (mode 1), up by turn each frame */
    Sint32 turn;                    /* +0x10 */
    SprayInit init;                 /* +0x14: the part's record */
} SprayEm;

/* the part's room (12 bytes, PartA's extra): the frame count, the aim angle, and the length of the part's flight */
typedef struct SprayPart {
    Uint16 count;                   /* +0x00: up by one a frame (in the wait and the flight) */
    Uint16 unk_02;
    Sint32 angle;                   /* +0x04: the aim angle (aim_angle (2, place)), the direction it is flown in */
    Float len;                      /* +0x08: the length flown from the place (0 to 0.65 in steps of 0.0125) */
} SprayPart;

SprayEm *spark_stream_make(Uint8 *rec);            /* 8C0C2C48: an emitter from a record (its task on list 3, 0x54), or 0 */
void spark_stream_update(void *work);               /* 8C0C2AA4: the emitter's update */
PartA *spark_stream_part(SprayInit *init);          /* 8C0C2A74: a part made from the record, and its place set up */
void spark_stream_part_init(PartA *p, SprayInit *init);     /* 8C0C29E0: the part's start */
Sint32 spark_stream_part_step(void *work);          /* 8C0C28B4: the part's step (called each frame; 1 ends it) */

#endif
