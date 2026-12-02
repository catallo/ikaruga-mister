/* puff_fx.h: the puffs (match/src/puff_fx.c): small sprites on list 4, each a task with a 0x1C-byte work: a grow
   kind (sprite 0x10903, its scale up 0.1 a frame) and a shrink kind (sprite 0x10A02, its life down 5 a frame). The
   life byte is also the colour the draw gives the sprite (draw_color_a's low byte). */
#ifndef PUFF_FX_H
#define PUFF_FX_H

#include "sdk.h"

/* a puff's work: 0x1C bytes, after the task header (puff_*_create) */
typedef struct Puff {
    Uint8 life;                     /* +0x00: the life; the colour and alpha the draw gives (0xFF when made by the grow kind) */
    Uint8 unk_01[3];                /* +0x01: not used */
    Uint32 flags;                   /* +0x04: the sprite's flags: 0x21000002 with bank 0x84 or 0x87 (create's second argument) */
    NJS_POINT3 pos;                 /* +0x08: where it is (the create's position) */
    NJS_POINT2 scale;               /* +0x14: its scale (both x and y); the grow kind's scale (0.25 when made) grows */
} Puff;

void puff_grow_update(void *work);
void puff_grow_draw(void *work);
void puff_grow_create(Uint8 alt, NJS_POINT3 *pos);
void puff_shrink_update(void *work);
void puff_shrink_draw(void *work);
void puff_shrink_create(Uint8 alt, Uint8 life, NJS_POINT3 *pos);

#endif
