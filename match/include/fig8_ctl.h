/* fig8_ctl.h: the figure-eight controller's draw and its bolt-ring phase (match/src/fig8_ctl.c). The controller is the
   task made by 8C0C7EB4 (work 0x4608 bytes, its task header (0x18) before it); fig8_boss.h has its other phase. */
#ifndef FIG8_CTL_H
#define FIG8_CTL_H

#include "sdk.h"
#include "model.h"
#include "collide.h"

typedef struct Fig8Ctl {
    Uint8 phase;                    /* +0x00: the update's switch (state 2 runs fig8_ring_step) */
    Uint8 state;                    /* +0x01: the step's state: 0 start, 1 wait for 60 frames, 2 wait for 300, 3 fires */
    Uint8 pad_02;
    Uint8 level;                    /* +0x03: 4, 2 or 0 by the stage setting: indexes the fire gaps */
    Uint8 flag_04;                  /* +0x04: set when the fans are made */
    Uint8 flag_05;
    Uint8 show_06;                  /* +0x06: not 0: the four arms, and the model's hit object, are drawn */
    Uint8 show_07;                  /* +0x07: not 0: the arms' hit objects are listed */
    Uint8 show_08;                  /* +0x08: not 0: the two side models (matrices +0x504, +0x544) are drawn for each side done */
    Uint8 show_09;                  /* +0x09: not 0: the sides' hit objects and lights are drawn */
    Uint8 show_0a;                  /* +0x0A: not 0: the shape and its model are drawn */
    Uint8 pad_0b;
    Uint16 timer;                   /* +0x0C: frames in the phase's state */
    Uint8 pad_0e[2];
    Sint32 angle;                   /* +0x10: its angle: 0x80 a frame */
    Float x, y;                     /* +0x14, +0x18: its place: the speed times the sine, the cosine and 38 */
    Float z;                        /* +0x1C: its depth (the draw's translate, less the camera's distance) */
    Sint32 turn_x, turn_y, turn_z;  /* +0x20, +0x24, +0x28: the model's turns (draw: y, then x, then z) */
    Uint8 pad_2c[0x0C];
    Uint8 done[4];                  /* +0x38: one for each arm: not 0 once it is gone */
    Float arm[4][3];                /* +0x3C: each arm's place (point_to_field of its offset), z zero */
    Float piece[16][3];             /* +0x6C: sixteen places the pieces start at (four for each of the four arms) */
    Float speed;                    /* +0x12C: up to 2.5 by 0.0125 a frame */
    Uint8 pick;                     /* +0x130: the arm the seekers come from next */
    Uint8 pad_131;
    Sint16 pick_wait;               /* +0x132: frames to the next seeker (0xC0 after one; the stage's flag 4 runs it up) */
    Uint8 count_a;                  /* +0x134: frames since the first wisp */
    Uint8 side_a;                   /* +0x135: the arm the first wisp comes from next */
    Uint8 count_b;                  /* +0x136 */
    Uint8 side_b;                   /* +0x137 */
    Uint8 count_c;                  /* +0x138 */
    Uint8 side_c;                   /* +0x139 */
    Uint8 pad_13a[2];
    Uint8 side_done[2];             /* +0x13C: one for each side: not 0 once it is gone */
    Uint8 pad_13e[2];
    Float side_pt[2][3];            /* +0x140: each side's place (point_to_field of the table's point), z zero */
    Uint8 pad_158[0x10];
    Sint32 shape_x, shape_y, shape_z;   /* +0x168, +0x16C, +0x170: the 0x30006 model's turns (drawn y, x, z) */
    Uint8 pad_174[0x2A];
    Uint8 motion;                   /* +0x19E: the model's motion number */
    Uint8 pad_19f;
    Float frame;                    /* +0x1A0: the model's motion frame */
    Uint8 pad_1a4[0xA0];
    Float matrix_244[16];           /* +0x244: the matrix at the controller's place (njGetMatrix) */
    HitObj obj[9];                  /* +0x284: the four arms', the model's (+0x384), the two sides' (+0x3C4, +0x404), +0x444, +0x484 */
    Float matrix_4c4[16];           /* +0x4C4: the arms' matrix (a shape's: shape_matrix_save) */
    Float matrix_504[16];           /* +0x504 */
    Float matrix_544[16];           /* +0x544 */
    Float matrix_584[16];           /* +0x584 */
    Float matrix_5c4[16];           /* +0x5C4 */
    ModelNode *nodes;               /* +0x604: its model's nodes (0x30000) */
    Uint8 pad_608[0x4608 - 0x608];
} Fig8Ctl;

void fig8_draw(void *work);         /* 8C0C533C */
void fig8_ring_step(Fig8Ctl *w);    /* 8C0C5E2C */

#endif
