/* ring_fx.h: rings of waves (wave_fx.h) and the draw of the 0x7C-byte task whose update is 8C08E998 (not in this
   file's range) (match/src/ring_fx.c) */
#ifndef RING_FX_H
#define RING_FX_H

#include "sdk.h"
#include "wave_fx.h"

/* the 0x7C-byte task's work as its draw reads it */
typedef struct RingTask {
    void *owner;                    /* +0x00: what it belongs to (boss_blast) */
    Float (*owner_matrix)[16];      /* +0x04: the owner's matrix */
    Float matrix[16];               /* +0x08: the matrix it is drawn in (njSetMatrix) */
    Float scale_a;                  /* +0x48: the first sprite's scale (phases 0, 1) */
    Float scale_b;                  /* +0x4C: the second's */
    Uint8 phase;                    /* +0x50: below 2: the two sprites; else one big and one of 12 */
    Uint8 alpha_a;                  /* +0x51 */
    Uint8 alpha_b;                  /* +0x52 */
    Uint8 unk_53;
    Uint16 timer;                   /* +0x54: frames (boss_blast_update) */
    Uint8 unk_56[2];
    NJS_POINT3 point;               /* +0x58: a place that is put through the matrix (hud_point_place) */
    Float reach;                    /* +0x64: how far the sprites turn about (boss_blast_update) */
    Float size;                     /* +0x68: the blast's size */
    Uint8 ring_phase;               /* +0x6C: the ring's phase */
    Uint8 unk_6d[3];
    Float scale_c;                  /* +0x70: the scale of the big sprite (phase 2 and up) */
    Uint8 alpha_c;                  /* +0x74 */
    Uint8 unk_75[3];
    Float ring;                     /* +0x78: the ring's factor */
} RingTask;

void wave_ring_in(Float *pos, Float size);
void wave_ring_out(Float *pos, Float size);
void ring_task_draw(void *work);

#endif
