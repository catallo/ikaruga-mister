/* fx44.h: the draws of a 0x44-byte effect task (fx44.c). Its update is 8C08C36C, which is not in this file; its
   create is 8C08C404. Fields as the draws read them. */
#ifndef FX44_H
#define FX44_H

#include "sdk.h"

typedef struct Fx44 {
    Uint32 unk_00;                  /* +0x00: the task's first word, not read by the draws */
    Uint32 sprite;                  /* +0x04: the sprite id */
    Uint8 unk_08[4];
    Float scale[2];                 /* +0x0C: the sprite's size (x, y) */
    Uint32 flags;                   /* +0x14: the sprite's flags */
    Uint8 unk_18[8];
    NJS_POINT3 pos;                 /* +0x20: where it is (njTranslate, or njTranslateEx for the draw_here one) */
    Uint8 unk_2c[12];
    Float z;                        /* +0x38: the depth (sprite_draw_here_z) or the nearer distance (sprite_draw_here_nearer) */
    Uint8 alpha;                    /* +0x3C: the byte put in the low byte of draw_color_a */
    Uint8 unk_3d[3];
    Uint32 angle;                   /* +0x40 */
} Fx44;

void fx44_draw_near(void *work);
void fx44_draw_z(void *work);
void fx44_draw_here(void *work);

#endif
