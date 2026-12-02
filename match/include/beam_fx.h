/* beam_fx.h: a beam: a bar down the screen that widens and narrows, with glides (glide_fx.h) that raise its
   alpha at the end (match/src/beam_fx.c). Its work is 0x6C bytes, list 5. */
#ifndef BEAM_FX_H
#define BEAM_FX_H

#include "sdk.h"

/* one corner of the beam's bar: x, y, z and a colour word */
typedef struct BeamVtx {
    Float x, y, z;
    Uint32 colour;                  /* alpha << 24 | a green-ish colour, changed a frame (beam_update) */
} BeamVtx;

/* the beam: its work 0x6C bytes */
typedef struct Beam {
    Uint8 alpha;                    /* +0x00: draw_color_a's alpha (glides raise it: the beam is the glide's holder) */
    Uint8 colour;                   /* +0x01: a counter 0..0x9F, its colour's step */
    Uint16 frames;                  /* +0x02 */
    Sint32 angle;                   /* +0x04: the sine of the end (+0x400 a frame from frame 0x131) */
    Float x, y, depth, sx, sy;      /* +0x08 (320), +0x0C (240), +0x10 (1.0017), +0x14 (1.0), +0x18 (1.0) */
    Float dx, dx2, dy2;             /* +0x1C: the first sprite's x offset; +0x20: the second's; +0x24: the second's y */
    Float width;                    /* +0x28: up 1.6 a frame to 72, then 64 times the sine */
    BeamVtx vtx[4];                 /* +0x2C: the bar's corners: x 320 -+ width; y 0 and 480 */
} Beam;

void beam_update(void *work);
void beam_draw(void *work);
void beam_create(Uint32 sound);
void spin_draw(void *work);

#endif
