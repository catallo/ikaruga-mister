/* burst_fx.h: the two small sprite effects of a burst (match/src/burst_fx.c): a halo that grows and fades, and a
   puff that fades; each a task on list 4 with its draw and its create. */
#ifndef BURST_FX_H
#define BURST_FX_H

#include "sdk.h"

/* a halo's work: 0x1C bytes after the task header (halo_create) */
typedef struct Halo {
    Uint8 alpha;                    /* +0x00: 0xFF at creation; down by 20 a frame; ends at 20 or less */
    Uint8 unk_01[3];
    Uint32 flags;                   /* +0x04: sprite flags (0x21000002 | 0x870000 or 0x840000) */
    NJS_POINT3 pos;                 /* +0x08: its place */
    Float scale[2];                 /* +0x14: the sprite's size (0.25 at creation); both up by 0.1 a frame */
} Halo;

/* a puff's work: 0x20 bytes after the task header (puff_create) */
typedef struct Puff {
    Uint8 alpha;                    /* +0x00: the life given at creation; down by 8 a frame; ends at 8 or less */
    Uint8 unk_01[3];
    Uint32 flags;                   /* +0x04: sprite flags (0x21000002 | 0x8D0000 or 0x810000) */
    Uint32 id;                      /* +0x08: the sprite (0x10904 or 0x10A03) */
    NJS_POINT3 pos;                 /* +0x0C: its place */
    Float scale[2];                 /* +0x18: the sprite's size (0.45 at creation) */
} Puff;

void halo_update(void *work);
void halo_draw(void *work);
void halo_create(Uint8 alt, NJS_POINT3 *pos);
void puff_update(void *work);
void puff_draw(void *work);
void puff_create(Uint8 alt, Uint8 life, NJS_POINT3 *pos);

#endif
