/* boss2_glide.h: a gliding piece of the second boss (match/src/boss2_glide.c): a 0x44-byte task on list 1 that moves
   at its speed each frame, its speed across eased toward +-0.05 by its side, and is an area probe at its place. Made
   by boss2_glide_make (task boss2_glide_update, draw boss2_glide_draw). */
#ifndef BOSS2_GLIDE_H
#define BOSS2_GLIDE_H

#include "sdk.h"
#include "collide.h"

typedef struct Boss2Glide {
    Float x;                        /* +0x00: its place across */
    Float y;                        /* +0x04: its place up */
    Float z;                        /* +0x08: its depth (the draw takes the camera's distance off it) */
    Float dx;                       /* +0x0C: its speed across (eases 0.001 a frame toward +-0.05) */
    Float dy;                       /* +0x10: its speed up */
    Float unk_14;                   /* +0x14: the spec's +0x20 (kept, not used) */
    Float y_limit;                  /* +0x18: the spec's +0x24: below it the speed across eases and the sound plays */
    Uint8 snd_due;                  /* +0x1C: 1 until its sound (0x102) has played (made for side 0) */
    Uint8 kind;                     /* +0x1D: the spec's +0x39: nonzero keeps it from the sound */
    Uint8 unk_1e;                   /* +0x1E: 0 */
    Uint8 side;                     /* +0x1F: the spec's +0x3A: 0 eases toward -0.05, else toward 0.05 and it is turned */
    Uint16 unk_20;                  /* +0x20: 0 */
    Uint8 unk_22[2];
    HitBox box;                     /* +0x24: its area (four points, box_init), probed by area_add at its place */
    Uint8 unk_3c[8];
} Boss2Glide;

Boss2Glide *boss2_glide_make(Sint32 *spec);        /* 8C0AA9F0 */
void boss2_glide_draw(void *work);                 /* 8C0AA874 */
void boss2_glide_update(void *work);               /* 8C0AA8FC */

#endif
