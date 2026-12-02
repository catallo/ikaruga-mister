/* trail_spark.h: the trailing sparks (match/src/trail_spark.c). A trail task (0x44 bytes, list 3) is made from a 0x40-byte
   spec by trail_task_make; it makes a spark (part_a_make, family A) every 8 frames while its left count lasts. */
#ifndef TRAIL_SPARK_H
#define TRAIL_SPARK_H

#include "sdk.h"
#include "part.h"

/* a trail task's work (0x44 bytes): the spec it was made from (0x40 bytes), then its frame counter and left count */
typedef struct TrailTask {
    Float x;                        /* +0x00: its place x (the spec's) */
    Float y;                        /* +0x04: its place y */
    Float unk_08[4];                /* +0x08 to +0x17 */
    Float speed_x;                  /* +0x18: the spec's speed x: its sign picks the side the sparks go to */
    Float speed_y;                  /* +0x1C: the spec's speed y (given to each spark) */
    Float side_a;                   /* +0x20: the spec's first float: a spark's extra x (its speed gain a frame) */
    Float side_b;                   /* +0x24: the second: a spark's extra y */
    Uint8 unk_28[0x17];             /* +0x28 to +0x3E */
    Uint8 count;                    /* +0x3F: the spec's count of puffs: the left count is set from it */
    Uint16 frame;                   /* +0x40: its frame counter (0 at its making) */
    Sint16 left;                    /* +0x42: the sparks left to make (from count) */
} TrailTask;

Sint32 trail_spark_step(void *work);           /* 8C0BFBD8 */
PartA *trail_spark_make(TrailTask *spec);      /* 8C0BFC58 */
void trail_task_update(void *work);            /* 8C0BFCB8 */
Sint32 trail_task_make(TrailTask *spec);       /* 8C0BFDB0 */

#endif
