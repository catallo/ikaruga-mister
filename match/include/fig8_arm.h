/* fig8_arm.h: an arm bolt of the figure-eight's arms phase (match/src/fig8_arm.c): a bolt turning about its centre, its
   radius growing and its angle turning each frame; it ends when hit (absorbed, or debris), when it leaves view, or when
   the stage stops the bolts. Its work is 0x88 bytes, on list 4, its task header before it. */
#ifndef FIG8_ARM_H
#define FIG8_ARM_H

#include "sdk.h"
#include "collide.h"

typedef struct Fig8Arm {
    Float x, y, z;                  /* +0x00: its place (z: the depth, drawn less the camera's distance) */
    Float depth;                    /* +0x0C: its sprite's depth (sprite_draw_here_z), flickering by 5e-5 a frame */
    Float px, py;                   /* +0x10: its place a frame before, then how far it moved in the frame */
    Uint8 unk_18[4];                /* +0x18 */
    Float margin;                   /* +0x1C: how far past the view it may go before it ends (30 by 40 is the view) */
    HitObj hit;                     /* +0x20: its hit object (team bit 0: its side; flag +0x23: set by a hit; hp +0x28) */
    Uint8 frame;                    /* +0x60: its sprite's frame (0 to 3), up a frame every second tick of counter */
    Uint8 counter;                  /* +0x61: the frames it has gone on */
    Uint8 unk_62[2];                /* +0x62 */
    Sint32 draw_angle;              /* +0x64: the angle its sprite is drawn at */
    Float cx, cy;                   /* +0x68, +0x6C: the centre it turns about */
    Sint32 angle;                   /* +0x70: its angle about the centre, up by angle_step a frame */
    Sint32 angle_step;              /* +0x74 */
    Float radius;                   /* +0x78: its distance from the centre, up by radius_step a frame */
    Float radius_step;              /* +0x7C */
    Sint32 sprite;                  /* +0x80: its sprite id, plus its frame */
    Uint8 unk_84[4];                /* +0x84 */
} Fig8Arm;

void fig8_arm_update(void *work);   /* 8C0CC214 */
void fig8_arm_draw(void *work);     /* 8C0CC0C0 */

#endif
