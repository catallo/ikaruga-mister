/* fig8_core.h: the figure-eight's core (match/src/fig8_core.c): made when the figure-eight controller ends; its task
   (update FUN_8c0cb290, draw fig8_core_draw, list 3, work 0x168). Its three models, its hit object and its glow. */
#ifndef FIG8_CORE_H
#define FIG8_CORE_H

#include "sdk.h"
#include "collide.h"

typedef struct Fig8Core {
    Uint8 state;                    /* +0x00: 0 when made */
    Uint8 unk_01[6];
    Uint8 glow;                     /* +0x07: nonzero: a glow sprite is drawn (glow_id, at glow_size) */
    Uint8 glow_alpha;               /* +0x08: the glow's alpha (draw_color_a) */
    Uint8 unk_09[3];
    Sint32 glow_id;                 /* +0x0C: the glow's sprite id */
    Float glow_size;                /* +0x10: the glow's size (up to an eighth more by rand) */
    Uint8 no_matrix;                /* +0x14: nonzero: the draw keeps the matrix it has (else njGetMatrix into +0x24) */
    Uint8 unk_15[0x0B];
    Float glow_scale;               /* +0x20: the second glow's size (drawn while above 0) */
    Float matrix[16];               /* +0x24: the matrix the draw saves */
    Uint8 unk_64[4];
    Float x, y, z;                  /* +0x68, +0x6C, +0x70: its place (mode 0 uses x and -y; mode 1 x, y and z) */
    Sint32 angle_x, angle_y, angle_z; /* +0x74, +0x78, +0x7C: its turns */
    Uint8 unk_80[4];
    Uint8 no_models;                /* +0x84: nonzero: its two side models are not drawn */
    Uint8 hit_on;                   /* +0x85: nonzero: its hit object is listed (in the camera's mode 1) */
    Uint8 unk_86[0x62];
    Float frame_a;                  /* +0xE8: the frame of the core model (0x40000) */
    Float frame_b;                  /* +0xEC: the frame of the side model (0x40001) */
    Float frame_c;                  /* +0xF0: the frame of the other side model (0x40002) */
    Uint8 unk_f4[0x34];
    HitObj hit;                     /* +0x128: its hit object (obj_init: team 0x35, hp 0xFFFF) */
} Fig8Core;

void fig8_core_make(void);          /* 8C0CBFF0 */
void fig8_core_draw(void *work);    /* 8C0CAFCC */

#endif
