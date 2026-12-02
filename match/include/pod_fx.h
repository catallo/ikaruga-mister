/* pod_fx.h: the effect a pod makes at its start (match/src/pod_fx.c): a task on list 3 that keeps a copy of its owner's
   first 0x40 bytes and a sound it started, which stops with the task. */
#ifndef POD_FX_H
#define POD_FX_H

#include "sdk.h"
#include "part.h"

/* the effect's work: 0x104 bytes (its task header before it, whose end routine stops its sound) */
typedef struct PodFx {
    Part part;                      /* +0x00: the part made from the owner (part_make) */
    Uint8 unk_68;                   /* +0x68: 0 at make */
    Uint8 team;                     /* +0x69: the owner's byte at +0x39 */
    Uint8 unk_6a;                   /* +0x6A: 0 at make */
    Uint8 unk_6b;                   /* +0x6B: 0 at make */
    Uint8 unk_6c;                   /* +0x6C: 0 at make */
    Uint8 unk_6d;                   /* +0x6D: 0 at make */
    Uint8 unk_6e;                   /* +0x6E: 1 at make */
    Uint8 pad_6f;
    Float unk_70;                   /* +0x70: 0.0 at make */
    Sint8 sound;                    /* +0x74: the sound port it started (-1 at make: none) */
    Uint8 pad_75[3];
    Float unk_78;                   /* +0x78: 40.0 at make */
    Uint8 unk_7c;                   /* +0x7C: 0 at make */
    Uint8 pad_7d[3];
    Sint32 unk_80;                  /* +0x80: 0x2000 at make */
    Sint32 unk_84;                  /* +0x84: 0 at make */
    Sint32 unk_88;                  /* +0x88: 0x4000 at make */
    Sint32 unk_8c;                  /* +0x8C: 0 at make */
    Uint8 pad_90[0x34];
    Uint8 owner_copy[0x40];         /* +0xC4: a copy of the owner's first 0x40 bytes */
} PodFx;

PodFx *pod_fx_make(Uint8 *owner);
void pod_fx_end(void *work);

#endif
