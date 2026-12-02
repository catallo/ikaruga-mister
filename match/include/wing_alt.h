/* wing_alt.h: the other kind of wing (match/src/wing_alt.c): a wing for each ship as wing.h's, in a 0x15C-byte work
   (the header before it) with the matrices further on. Its task is list 2 (update not in this file, draw
   wing_alt_draw 8C0B622C). Its place swings from start to goal by the progress; the waves are made from the wing's
   place (wave_pos) and angles. */
#ifndef WING_ALT_H
#define WING_ALT_H

#include "sdk.h"
#include "wave_fx.h"

/* the work: each wing (index 0 and 1) with its place and angles, its start and goal, and its matrix */
typedef struct WingAlt {
    Uint8 state;                    /* +0x00: the update's state */
    Sint8 side[2];                  /* +0x01: each wing's colour (0 or 1); -1 for none (the wing is off) */
    Uint8 unk_03;
    Sint16 frame;                   /* +0x04: the frames the update has run */
    Uint8 unk_06[2];
    NJS_POINT3 pos[2];              /* +0x08: each wing's place (wing_alt_place) */
    Sint32 rot[2][3];               /* +0x20: each wing's angles (x, y, z) */
    Uint8 unk_38[4];
    NJS_POINT3 start[2];            /* +0x3C: the place each wing swings from */
    NJS_POINT3 goal[2];             /* +0x54: the place each wing swings to */
    Sint32 start_rot[2][3];         /* +0x6C: the angles it starts from */
    Sint32 goal_rot[2][3];          /* +0x84: the angles it goes to */
    Sint32 progress;                /* +0x9C: the swing's angle: 0 to 0x8000, then the place and angles are the goal's */
    Uint8 unk_a0[8];
    NJS_POINT3 wave_pos[2];         /* +0xA8: each wing's wave's place */
    Float drift;                    /* +0xC0 */
    Float matrix[2][16];            /* +0xC4: each wing's matrix (njGetMatrix in wing_alt_draw_one) */
    Uint8 unk_144[0x18];            /* +0x144: the flares and the waves (the update's) */
} WingAlt;

void wing_alt_draw_one(Sint32 i, WingAlt *w);                   /* 8C0B6070 */
void wing_alt_draw(WingAlt *w);                                 /* 8C0B622C: the task's draw: both wings */
void wing_alt_place(Uint32 i, WingAlt *w);                      /* 8C0B624C */
Sint32 wing_alt_place_all(WingAlt *w);                          /* 8C0B63CC: 1 when the progress is past 0x7FFF */
Wave *wing_alt_wave_a(Uint32 colour, Float *pos, Sint32 *rot);  /* 8C0B63FC: the charge wave (returned) */
Wave *wing_alt_wave_b(Uint32 colour, Float *pos, Sint32 *rot);  /* 8C0B64B4: the burst wave (returned) */

#endif
