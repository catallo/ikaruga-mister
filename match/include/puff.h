/* puff.h: the puffs (match/src/puff.c): tasks on list 2 that fall from a place by their speed, spinning, and the
   sequence that makes them over the stage's position (puff_seq_update) and lights the light at its end */
#ifndef PUFF_H
#define PUFF_H

#include "sdk.h"

/* a puff's work: 0x2C bytes after the task header (dust_puff_create) */
typedef struct Puff {
    Uint8 kind;                     /* +0x00: the create's byte: the sprite's glow (draw_color_b's top byte) */
    Uint8 unk_01[3];
    Uint32 sprite;                  /* +0x04: the sprite id: 0x1020C + (rand16 & 3) */
    Float x, y, z;                  /* +0x08: the place (z 0 when made); y starts at 100 and falls by vy */
    Float vy;                       /* +0x14: the fall a frame: p5 * rand_f + p4 */
    Float scale[2];                 /* +0x18: the sprite's scale (p7 * rand_f + p6, twice) */
    Float dz;                       /* +0x20: the nearer distance of the draw: p3 - vy */
    Sint32 angle;                   /* +0x24: rand16 when made, up by spin each frame */
    Sint32 spin;                    /* +0x28: the create's last argument */
} Puff;

/* the puff sequence's work: 4 bytes after the task header (puff_seq_start) */
typedef struct PuffSeq {
    Uint8 state;                    /* +0x00: 0 waits for timer 32, 1 and 2 make puffs, 3 ends at timer 0x740 */
    Uint8 unk_01;
    Uint16 timer;                   /* +0x02: frames in the sequence */
} PuffSeq;

void dust_puff_draw(void *work);
void dust_puff_update(void *work);
void dust_puff_create(Float p1, Float p2, Float p3, Float p4, Float p5, Float p6, Float p7, Uint8 kind, Sint32 spin);
void puff_seq_update(void *work);
void puff_seq_start(void);

#endif
