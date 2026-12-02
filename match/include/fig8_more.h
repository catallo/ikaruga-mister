/* fig8_more.h: the figure-eight controller's shape phase and its make (match/src/fig8_more.c). The work is Fig8Ctl's
   (fig8_ctl.h, 0x4608 bytes, its task header (0x18) before it); Fig8Shape overlays the fields of the shape phase that
   Fig8Ctl does not name. */
#ifndef FIG8_MORE_H
#define FIG8_MORE_H

#include "sdk.h"
#include "collide.h"
#include "fig8_ctl.h"

typedef struct Fig8Shape {
    Uint8 pad_00;
    Uint8 state;                    /* +0x01: 0 start, 1 wait for 60 frames and fire, 2 set up, 3 the waves */
    Uint8 pad_02;
    Uint8 level;                    /* +0x03: 4, 2 or 0 by the stage setting: indexes the wave gaps */
    Uint8 flag_04;                  /* +0x04: set at the end of the wait */
    Uint8 pad_05[7];
    Uint16 timer;                   /* +0x0C: frames in the state */
    Uint8 pad_0e[2];
    Sint32 angle;                   /* +0x10: its angle: 0x80 a frame */
    Float x, y;                     /* +0x14, +0x18: its sway: the speed times the sine, and the cosine and 15 */
    Uint8 pad_1c[0x142];
    Uint8 rock_on;                  /* +0x15E: not 0 while the rock (the 16 frames' turn about z) runs */
    Uint8 rock_t;                   /* +0x15F: its frame */
    Uint8 wave_n;                   /* +0x160: the waves fired: its low bit picks the pattern */
    Uint8 pad_161;
    Uint16 tick;                    /* +0x162: frames since the last wave */
    Uint16 period;                  /* +0x164: the frames between waves: 0x51, down by 2 to the level's gap */
    Uint8 pad_166[2];
    Sint32 turn_x, turn_y, turn_z;  /* +0x168, +0x16C, +0x170: the shape's turns (turn_z is the rock's) */
    Float rock_a, rock_b;           /* +0x174, +0x178: the rock's two ends of turn_z (98304 and 0, by the team bit) */
    Float speed;                    /* +0x17C: up to 2.5 by 0.0125 a frame */
    Float pos[3];                   /* +0x180: where the waves start: x, y + 20, 1.0004 */
    Sint32 step;                    /* +0x18C: the waves' angle step: 0x1000 */
    Uint8 pad_190[0x484 - 0x190];
    HitObj shape_obj;               /* +0x484: the shape's hit object */
} Fig8Shape;

void fig8_shape_step(Fig8Shape *w);     /* 8C0C6BAC */
void fig8_make(Uint8 kind);             /* 8C0C7EB4 */

#endif
