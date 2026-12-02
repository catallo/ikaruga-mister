/* shot_spark.h: the edge sparks a shot throws (match/src/shot_spark.c). PartInit is the 0x3C init struct a part is
   made from (part_make of body.c reads it): the place, zeros, and the flag at +0x38. */
#ifndef SHOT_SPARK_H
#define SHOT_SPARK_H

#include "sdk.h"

typedef struct PartInit {
    Float x;                        /* +0x00 */
    Float y;                        /* +0x04 */
    Float z;                        /* +0x08: 0 */
    Sint32 zero0c;                  /* +0x0C */
    Sint32 zero10;                  /* +0x10 */
    Sint32 zero14;                  /* +0x14 */
    Uint8 unk_18[0x20];             /* +0x18: not set by the caller */
    Uint8 flag;                     /* +0x38 */
    Uint8 unk_39[3];
} PartInit;

void edge_spark_make(Float x, Float y, Uint8 flag);     /* 8C0A7348 */
Sint32 edge_spark_step(void *work);                     /* 8C0A724C */
void shot_edge_update(void *work);                      /* 8C0A73CC */
Sint32 bounce_part_step(void *work);                    /* 8C0A7810 */

#endif
