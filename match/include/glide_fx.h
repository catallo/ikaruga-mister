/* glide_fx.h: a sprite that glides from a start place to the screen's (match/src/glide_fx.c): its place follows a
   sine from the start to the end, and its alpha fades with its counter. */
#ifndef GLIDE_FX_H
#define GLIDE_FX_H

#include "sdk.h"

/* the glide: its work 0x48 bytes, list 5 */
typedef struct Glide {
    Uint8 alpha;                    /* +0x00: the sprite's alpha (draw_color_a's top byte): up 10 to 0x78, down 10 at the end */
    Uint8 unk_01[3];
    Uint8 *holder_alpha;            /* +0x04: a byte whose alpha is raised 3 a frame at the end (0xFF at most) */
    Float x, y;                     /* +0x08, +0x0C: the sprite's place (the sine from start to end) */
    Float depth;                    /* +0x10: the depth (+0x38) */
    Float sx, sy;                   /* +0x14, +0x18: the sprite's scale (the sine from +0x28 to +0x40) */
    Float start_x, start_y, start_y2, start_s;   /* +0x1C, +0x20, +0x24, +0x28 */
    Float unk_2C;                   /* +0x2C */
    Float end_x, end_y;             /* +0x30, +0x34: 320 and 240 */
    Float end_depth, unk_3C, end_s; /* +0x38: 1.0017, +0x3C: 1.0, +0x40: 1.0 */
    Sint32 counter;                 /* +0x44: an angle, up 0x200 a frame */
} Glide;

void glide_update(void *work);
void glide_draw(void *work);
void glide_create(Uint8 *holder_alpha, Float *values);

#endif
