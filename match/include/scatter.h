/* scatter.h: the scattered pieces of stage 1 (match/src/scatter.c): up to 42 at once on list 0, each made from a
   record: it waits while the global DAT_8c1e7d68 is set, flies a while, then turns and drifts to one side. */
#ifndef SCATTER_H
#define SCATTER_H

#include "sdk.h"

/* a scattered piece's work: 0x28 bytes after the task header (scatter_create) */
typedef struct Scatter {
    Uint8 state;                    /* +0x00: 0 waits, 1 flies for its time (timer), 2 drifts (ends low on the field) */
    Uint8 done;                     /* +0x01: the draw's result: model_draw_motion's (ends in state 2 when set) */
    Uint8 side;                     /* +0x02: the record's byte at +0x38: the model is drawn the other way when set */
    Uint8 dir;                      /* +0x03: the record's byte at +0x3A: 0 drifts one way, else the other */
    Uint8 mflags;                   /* +0x04: motion_step's flags (1 at creation, 0 when drifting starts) */
    Uint8 motion;                   /* +0x05: the motion number: 1 or 2 when drifting starts (by its x) */
    Uint16 timer;                   /* +0x06: the record's byte at +0x39 << 5: the frames it waits to drift */
    Uint16 count;                   /* +0x08: frames it has been up */
    NJS_POINT3 pos;                 /* +0x0C: its place: the record's, its z 30 more */
    Sint32 angle;                   /* +0x18: its turn about z: vx * 2048 in state 2 */
    Float frame;                    /* +0x1C: the motion's frame, stepped by motion_step */
    Float vy;                       /* +0x20: its speed in y (-0.05 at creation): added to pos.z each frame */
    Float vx;                       /* +0x24: its speed in x (0 at creation): changed by 0.025 in state 2 */
} Scatter;

void scatter_update(void *work);
void scatter_draw(void *work);
Scatter *scatter_create(void *rec);

#endif
