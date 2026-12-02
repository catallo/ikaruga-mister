/* absorb.h: the puffs of absorbed bullets (match/src/absorb.c): when a player absorbs bullets, a puff flies from the
   place to the ship and fades; absorb_puff_create gives the power for them too (power_add) */
#ifndef ABSORB_H
#define ABSORB_H

#include "sdk.h"
#include "sprite.h"

/* the place a puff is made at (the bullet or the piece it comes from): the fields it reads, 0x24 bytes */
typedef struct AbsorbSrc {
    NJS_POINT3 pos;                 /* +0x00 */
    Uint32 unk_0C;                  /* +0x0C */
    NJS_POINT3 vel;                 /* +0x10: the speed it is given */
    Uint8 unk_1C[6];                /* +0x1C */
    Uint8 kind_bits;                /* +0x22: bit 0 clear: kind 4, else 7 */
    Uint8 side_bits;                /* +0x23: bit 3: the ship on the right (ships_q[1]) */
} AbsorbSrc;

/* a puff: its work 0x3C bytes, a task on list 4 */
typedef struct Puff {
    Uint8 side;                     /* +0x00: the ship it flies to (0 or 1) */
    Uint8 alpha;                    /* +0x01: 0xFF, down by 0x10 a frame; ends below 0x10 */
    Uint8 kind;                     /* +0x02: the sprite flags' kind (4 or 7) */
    Uint8 unk_03;
    NJS_POINT3 pos;                 /* +0x04 */
    NJS_POINT3 vel;                 /* +0x10: pulled toward the ship by home */
    Float home;                     /* +0x1C: the pull toward the ship: 0 up by 0.0125 to 0.125 */
    Float scale;                    /* +0x20: 0.75 * n + 0.25, down by 0.25 a frame to 0.25 */
    Uint32 rnd;                     /* +0x24: rand16 at creation: the sprite's angle */
    NJS_POINT3 rel;                 /* +0x28: its place from the ship at creation */
    Float timer;                    /* +0x34: 100, down by 10 a frame: the glow's alpha while it is above 0 */
    Float grow;                     /* +0x38: n * 0.125, up by 0.04 each frame the timer is drained */
} Puff;

void absorb_puff_create(AbsorbSrc *src, Uint32 n);
void absorb_puff_one(AbsorbSrc *src);
void absorb_puff_update(void *work);
void absorb_puff_draw(void *work);

#endif
