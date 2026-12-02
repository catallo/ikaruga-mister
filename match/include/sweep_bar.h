/* sweep_bar.h: the sweep bar (match/src/sweep_bar.c): a task (list 0, work 0x88) with two strips of four vertices
   that moves across the screen, its colour brightening once it is past the middle */
#ifndef SWEEP_BAR_H
#define SWEEP_BAR_H

#include "sdk.h"

/* one vertex as njDrawPolygon2DExSetData takes it: place and colour (ARGB, alpha 0xFF except where noted) */
typedef struct SweepVtx {
    Float x, y, z;                  /* +0x00: the place (z 0.02) */
    Uint32 colour;                  /* +0x0C */
} SweepVtx;

/* a sweep bar's work: 0x88 bytes after the task header (sweep_bar_create) */
typedef struct SweepBar {
    SweepVtx strip_a[4];            /* +0x00: the left strip: written only while the sweep is short of 640 */
    SweepVtx strip_b[4];            /* +0x40: the right strip: always written */
    Uint8 r, g, b;                  /* +0x80: the colour (created 200, 145, 100); each up by 1 a frame past 320, to 200 */
    Uint8 unk_83;                   /* +0x83: not used */
    Float sweep;                    /* +0x84: 0 at creation, 8 more each frame; the task ends past 1040 */
} SweepBar;

void sweep_bar_update(void *work);
void sweep_bar_create(void);

#endif
