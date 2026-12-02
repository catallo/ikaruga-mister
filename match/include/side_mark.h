/* side_mark.h: a side's colour mark on the screen at a stage's start (match/src/side_mark.c): its task and its routines. */
#ifndef SIDE_MARK_H
#define SIDE_MARK_H

#include "sdk.h"

typedef struct SideMark {       /* 0x10 bytes: the task made by side_mark_make (list 5, no update, draw side_mark_draw) */
    Uint8 colour;               /* +0x00: 0 draws the sprites 0x50900 and 0x50901; not 0 draws 0x50902 to 0x50904 */
    Uint8 unk_01;               /* +0x01 */
    Uint16 timer;               /* +0x02: 240 at make, down by 1 a frame; at 0 the task ends */
    Float x, y, z;              /* +0x04: the place on the screen: x 296 (colour 0) or 280, y 240, z 1.0017 (no scale) */
} SideMark;

void side_mark_make(Uint8 colour);                  /* 8C0D4388: a side's mark for the colour */
void side_mark_draw(void *work);                    /* 8C0D42AC: the mark's draw (and its end when the timer is up) */
void side_mark_start(void);                         /* 8C0D4400: the stage's start: the colour of the side that plays */

#endif
