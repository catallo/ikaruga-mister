/* stage_bar.h: the stage's progress bar (match/src/stage_bar.c): a task on list 5 with three quads, and the
   points the HUD turns and places (hud_point_turn, hud_point_place) */
#ifndef STAGE_BAR_H
#define STAGE_BAR_H

#include "sdk.h"

/* a vertex of a bar's quad: x, y, z and the colour (4 words) */
typedef struct BarVertex {
    Float x;
    Float y;
    Float z;                        /* 1.0 (set when the bar is made) */
    Uint32 colour;                  /* the colour the draw takes */
} BarVertex;

/* one quad of a bar: a strip of four vertices (0x40 bytes), as njDrawPolygon takes it */
typedef struct BarQuad {
    BarVertex v[4];
} BarQuad;

/* the stage bar's work: 0xC8 bytes, after its task header */
typedef struct StageBar {
    BarQuad q[3];                   /* +0x00: the done part, the section's part, the rest of the stage */
    Uint16 start;                   /* +0xC0: the first place of the section (stage_bar_set) */
    Uint16 end;                     /* +0xC2: the last place of the section */
    Uint16 timer;                   /* +0xC4: frames the bar has been in state 1 */
    Uint8 state;                    /* +0xC6: 0 to set the quads, 1 waits 91 frames, 2 is the last quad only */
    Uint8 pad[1];
} StageBar;

void stage_bar_update(void *work);            /* 8C08FD34 */
void stage_hud_create_q(void);
void stage_bar_set(void *ev);
void hud_point_turn(NJS_POINT3 *ps, NJS_POINT3 *pd);
void hud_point_place(NJS_POINT3 *p);

#endif
