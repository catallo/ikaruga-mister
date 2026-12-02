/* ramp.h: the ramp (match/src/ramp.c): seven models in a line, drawn at the stage's place (ramp_draw, made by
   ramp_make's task ramp_update, which ends the ramp when the stage is past 500); and a bar of models that scrolls
   along it (ramp_bar_draw, ramp_bar_update: task of work 0x14, list 0). */
#ifndef RAMP_H
#define RAMP_H

#include "sdk.h"

/* the bar's work: 0x14 bytes, with its task header before it */
typedef struct RampBar {
    Uint8 state;                    /* +0x00: 0 opens its speed to 0.5, 1 waits for the stage to pass 700, 2 scrolls */
    Uint8 from;                     /* +0x01: the first model drawn (4 from state 1 on) */
    Uint8 to;                       /* +0x02: the model after the last drawn (7 from state 1 on) */
    Uint8 pad_03;
    NJS_POINT3 pos;                 /* +0x04: its place: z scrolls from -120, back by 160 when past it */
    Float speed;                    /* +0x10: its scroll a frame (0 to 0.5, +0.001 a frame in state 0) */
} RampBar;

void ramp_make(void);                           /* 8C0B5C70 */
void ramp_draw(void *work);                     /* 8C0B5A90 */
void ramp_update(void *work);                   /* 8C0B5B20 */
void ramp_bar_draw(void *work);                 /* 8C0B5B48 */
void ramp_bar_update(void *work);               /* 8C0B5BE8 */

#endif
