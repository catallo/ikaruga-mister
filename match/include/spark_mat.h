/* spark_mat.h: a spark drawn in a matrix (match/src/spark_mat.c): a small sprite at a place in the matrix (the spark's z
   and its angle turn it), made by spark_mat_make (8C0CE73C) for the task at 8C0CE8F0 (its two matrices are at +0x178 and
   +0x1B8). Its task is list 4, work 0x20 bytes with the header before it; its update is spark_mat_update (8C0CE6B4) and
   its draw spark_mat_draw (8C0CE638). */
#ifndef SPARK_MAT_H
#define SPARK_MAT_H

#include "sdk.h"

typedef struct SparkMat {
    Uint8 alpha;                    /* +0x00: 0xFF when made; the draw's alpha (draw_color_a's top byte); the update takes 0x33 a
                                       frame and the spark ends when it is under 0x34 */
    Uint8 unk_01;
    Uint16 frame;                   /* +0x02: frames the update has run */
    Float (*matrix)[16];            /* +0x04: the matrix the spark is drawn in (njSetMatrix) */
    Uint32 flags;                   /* +0x08: the sprite flags: 0x21000000, with 0x840000 (colour 1) or 0x870000 (colour 0) */
    Uint32 sprite;                  /* +0x0C: the sprite id: 0x11000 + (rand16 & 15) at make, changed on the update's odd frames */
    Sint32 angle;                   /* +0x10: the angle the spark turns about y (rand16 when made) */
    Float z;                        /* +0x14: its depth in the matrix: 0.5 when made, then up by 1.5 a frame */
    NJS_POINT2 scale;               /* +0x18: its scale (x: 0.1 to 0.125 in either sign, y: 0.05 to 0.0525), up by 1.125 and 1.5 a frame */
} SparkMat;

void spark_mat_make(Uint32 side, Float (*matrix)[16]);    /* 8C0CE73C: a spark at a matrix for ship side's colour */
void spark_mat_update(void *work);                  /* 8C0CE6B4: the spark's update (task_end when it is faded) */
void spark_mat_draw(void *work);                    /* 8C0CE638: the spark's draw: in its matrix, turned, its sprite */

#endif
