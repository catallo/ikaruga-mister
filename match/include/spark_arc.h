/* spark_arc.h: the sparks of the figure-eight controller (match/src/spark_arc.c): a spark flies its place along a half
   turn of sine from one place to another, then fires wisps from it. Its work is the spark's own (the spark's task
   header before it). */
#ifndef SPARK_ARC_H
#define SPARK_ARC_H

#include "sdk.h"

typedef struct SparkArc {
    Uint8 pad_00[4];
    Uint8 state;                    /* +0x04: 0 make, 1 flies its arc, 2 fires its wisps, then past the end */
    Uint8 side;                     /* +0x05: the spark's side (0 or 1): its table entries and its kind of wisp */
    Uint8 pad_06;
    Uint8 counter;                  /* +0x07: the fire count; its low 2 bits pick the fan's spread (side 0) */
    Uint16 timer;                   /* +0x08: frames since the flight ended, or since the last fire */
    Sint32 angle_t;                 /* +0x0C: the arc's angle: 0 to 0x4000 (njSin of it gives the mix of from and to) */
    Uint8 pad_10[5];
    Uint8 index;                    /* +0x15: which table entry is the fire time */
    Uint8 pad_16[6];
    Float place[3];                 /* +0x1C: the spark's place (from and to mixed by the sine) */
    Sint32 unk_28;                  /* +0x28: 0 at make */
    Sint32 aim;                     /* +0x2C: the wisps' angle, turned toward the aim by aim_turn_to (0x8000 at make) */
    Sint32 unk_30;                  /* +0x30: 0 at make */
    Float wisp_pos[3];              /* +0x34: where the wisps are fired from */
    Float from[3];                  /* +0x40: the arc's start place */
    Float to[3];                    /* +0x4C: the arc's end place */
} SparkArc;

Sint32 spark_fan_step(SparkArc *s);     /* 8C0C6488 */
Sint32 spark_aim_step(SparkArc *s);     /* 8C0C690C */

#endif
