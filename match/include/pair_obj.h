/* pair_obj.h: the big object of stage 1's pair (match/src/pair_obj.c): its work of 0x1C8 bytes, made by
   big_make from a spec of 0x40 bytes (pair_create's table), updated by big_update, drawn by pair_draw (pair_fx.c). */
#ifndef PAIR_OBJ_H
#define PAIR_OBJ_H

#include "sdk.h"
#include "collide.h"
#include "model.h"

typedef struct BigObj {
    Uint8 done;                     /* +0x00: part_init clears; pair_draw sets it from the model's draw */
    Uint8 unk_01[3];
    NJS_POINT3 pos;                 /* +0x04 */
    NJS_POINT3 move;                /* +0x10: its move in a frame (first x, y; part_init) */
    Sint32 ang[3];                  /* +0x1C: from the spec (part_init); +0x20 is turned toward the ship */
    HitObj hit;                     /* +0x28 (hp at +0x30) */
    Uint8 state;                    /* +0x68: which of the two forms: 0 has 19 places drawn, 1 has 1 */
    Uint8 unk_69;                   /* +0x69: 0 at creation */
    Uint8 unk_6a[2];
    Uint8 count;                    /* +0x6C: from the spec; when 0 a new one is made as this ends */
    Sint8 midi;                     /* +0x6D: sound ports (-1 none) */
    Sint8 shot;                     /* +0x6E */
    Uint8 unk_6f;
    Sint32 unk_70;                  /* +0x70: 0 at creation */
    Uint8 unk_74[4];
    Sint32 turn;                    /* +0x78: the step aim_turn_to turns by (0 at creation) */
    Uint8 unk_7c[4];
    Uint32 spec[16];                /* +0x80: a copy of the spec (+0xB8 is a flag pair_model reads, +0xBE counts) */
    Uint32 *spec_ptr;             /* +0xC0 */
    Float frame;                    /* +0xC4: the model's motion frame */
    NJS_POINT3 arm[19];             /* +0xC8: its places (the first is where the sound is) */
    Uint8 unk_1ac[4];
    Float length;                   /* +0x1B0 */
    Sint32 angle;                   /* +0x1B4 */
    void (*step)(void *work);       /* +0x1B8: its move (from the table by the spec) */
    Uint8 *parent;                  /* +0x1BC */
    Uint8 *owner;                   /* +0x1C0: the controller's byte (a count) */
    ModelNode *nodes;               /* +0x1C4 */
} BigObj;

void big_end(void *work);
void big_update(void *work);
BigObj *big_make(Uint32 *spec);

#endif
