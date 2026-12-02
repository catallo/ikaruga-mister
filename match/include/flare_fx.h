/* flare_fx.h: the flare that gathers at a player's ship (match/src/flare_fx.c): a task on list 2 (work 0x9C),
   made at the ship's place by a stage's script routine, which has 6 states: it glows, throws out spins (spin_fx.h)
   in rising numbers, then closes in and fades. */
#ifndef FLARE_FX_H
#define FLARE_FX_H

#include "sdk.h"

typedef struct Flare {
    void *owner;                    /* +0x00: the task's work whose ending ends this one */
    void *matrix;                   /* +0x04: the matrix its place is relative to (njSetMatrix) */
    NJS_POINT3 pos;                 /* +0x08: its place there (njTranslateEx) */
    Float size[2];                  /* +0x14: the size of its two crossed sprites: [0] 0.75, down to 0.1, then [1] 0.05 */
    Sint32 sprite;                  /* +0x1C: the crossed sprite's id: 0x1050C + 4 frames of its tick */
    Uint8 spin_stop;                /* +0x20: the byte its spins take as their stop (stays 0) */
    Uint8 tick;                     /* +0x21: counts every frame; picks the sprite's frame */
    Uint16 frames;                  /* +0x22: frames in the state (and in total, for state 0 and 1) */
    Uint16 hold;                    /* +0x24: how many frames state 4 lasts */
    Uint8 state;                    /* +0x26: 0 and 1 gathering, 2 and 3 closing in, 4 held, 5 fading out */
    Uint8 player;                   /* +0x27: the ship (bit 0x80 of the creator's flags) */
    Uint8 alpha_cross;              /* +0x28: the crossed sprites' alpha: starts at 0x7F, down by 4 in state 5 */
    Uint8 alpha_glow;               /* +0x29: the big sprite's alpha (1 a frame from frame 60) */
    Uint8 alpha_line;               /* +0x2A: the line sprite's alpha (up from frame 120) */
    Uint8 unk_2b;
    Float glow;                     /* +0x2C: the glow sprite's size; 0.0005 up a frame in state 1, 1.0 at state 2 */
    Float scale;                    /* +0x30: the big sprite's scale (1.0, 0 from state 2) */
    Float line_scale;               /* +0x34: the line sprite's scale (0.75 at the start) */
    Float line_grow;                /* +0x38: added to line_scale each frame: up to 0.0075 */
    Float matrix_out[16];           /* +0x3C: the matrix at its place (njGetMatrix: the spins are drawn in it) */
    Float spin_a;                   /* +0x7C: the first spins' offset: up 0.025 a frame to 2.5 */
    Float spin_a_decay;             /* +0x80: and their decay: up 7.5e-06 a frame (from 0.025) */
    Float spin_b;                   /* +0x84: the second spins' offset: up 0.125 a frame to 5 */
    Float spin_b_decay;             /* +0x88: and their decay (0.025: up to 0.025) */
    Float spin_a_scale;             /* +0x8C: the first spins' scale: up to 0.015 */
    Float spin_b_scale;             /* +0x90: the second spins' scale: up to 0.03 */
    Sint32 angle;                   /* +0x94: the line sprite's angle: where the screen's middle is */
    Float glow_min;                 /* +0x98: the least the glow shrinks to (the creator's first argument) */
} Flare;

void flare_draw(void *work);
void flare_update(void *work);
Flare *flare_create(Float glow_min, void *owner, void *matrix, Uint32 flags, Uint16 hold);

#endif
