/* spark.h: the sparks (match/src/spark.c): small particles thrown out from a place at a speed, slowing down and
   fading, each a task on list 4 (spark_create). sparks_burst_q (8C08C168) makes several of them. */
#ifndef SPARK_H
#define SPARK_H

#include "sdk.h"

/* a spark's work: 0x2C bytes, after the task header (spark_create) */
typedef struct Spark {
    Uint32 colour;                  /* +0x00: the colour the draw gives it (the flags of sprite_draw_here) */
    Uint32 sprite;                  /* +0x04: its sprite id (spark_create's flags argument, 0x10A02) */
    NJS_POINT3 pos;                 /* +0x08: where it is */
    NJS_POINT3 vel;                 /* +0x14: its speed (polar_point: the length and the angle given) */
    Float life;                     /* +0x20: the life left: down by fade a frame; the spark ends below it */
    Float shown;                    /* +0x24: the life, a copy taken each frame (drawn as its scale) */
    Float fade;                     /* +0x28: the life lost a frame: 0.01 plus up to 0.0075 */
} Spark;

void spark_update(void *work);
void spark_draw(void *work);
void spark_create(Uint32 flags, Uint32 colour, NJS_POINT3 *pos, Sint32 angle, Float speed, Float life);

#endif
