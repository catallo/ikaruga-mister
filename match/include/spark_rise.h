/* spark_rise.h: the rising sparks (match/src/spark_rise.c): a task on list 3 (work 0x28) with its sprite drawn at its place. */
#ifndef SPARK_RISE_H
#define SPARK_RISE_H

#include "sdk.h"

typedef struct SparkRise {          /* 0x28 bytes */
    Float pos[3];                   /* +0x00: its place (the record's three floats) */
    Float scale;                    /* +0x0C: its sprite's scale: 2 when made, down 0.0625 a frame in state 0 */
    Float vy;                       /* +0x10: 1 when made; in state 1, njCos of its angle */
    Float size;                     /* +0x14: the size it is made with (fr4): the second sprite's scale is this too */
    Uint32 flags;                   /* +0x18: the sprite's flags: 0x870000 for kind 0, else 0x840000 */
    Uint8 state;                    /* +0x1C: 0 rising and fading in (alpha up by 8), 1 spinning and fading out */
    Uint8 alpha;                    /* +0x1D: the byte put in draw_color_a's top byte */
    Uint16 frame;                   /* +0x1E: the frame count */
    Uint32 rnd;                     /* +0x20: rand16, new every 4 frames: the second sprite's angle */
    Sint32 angle;                   /* +0x24: the spin angle, up 0x200 a frame in state 1 up to 0x4000 */
} SparkRise;

void spark_rise_make(Float size, Uint8 kind, Float *at);   /* 8C0C281C */
void spark_rise_step(void *work);                          /* 8C0C2748: the task's update */
void spark_rise_draw(void *work);                          /* 8C0C265C: the task's draw */

#endif
