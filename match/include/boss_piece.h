/* boss_piece.h: a piece of the big boss (match/src/boss_piece.c): a sprite that flies from one of the boss's six points
   at its angle and speed, on list 4, with a hit object. It ends when it leaves the playfield (its radius past 30 by 40), when
   its object is hit, or when it hits the boss's area. */
#ifndef BOSS_PIECE_H
#define BOSS_PIECE_H

#include "sdk.h"
#include "collide.h"

/* a piece's work: 0x74 bytes, its task header before it */
typedef struct BossPiece {
    NJS_POINT3 pos;                 /* +0x00: its place (x, y; z is zero at make) */
    Float depth;                    /* +0x0C: its depth: the point's z, or 1.0005 when that is zero */
    NJS_POINT3 vel;                 /* +0x10: its velocity: the polar point of its speed at its angle */
    Float radius;                   /* +0x1C: 2.5: the margin past the playfield at which it ends */
    HitObj obj;                     /* +0x20: its hit object */
    Uint8 frame;                    /* +0x60: its frame, 0 to 3 */
    Uint8 counter;                  /* +0x61: frames counted: its frame moves every other one */
    Uint8 pad_62[2];
    Sint32 angle;                   /* +0x64: its angle (the sprite's angle) */
    Sint32 sprite;                  /* +0x68: its sprite's id base (0x10404) plus its frame */
    Uint8 pad_6c[4];
    NJS_POINT2 *scale;              /* +0x70: its scale (8C0F6BF4), or 0 for none */
} BossPiece;

void boss_piece_draw(void *work);                                           /* 8C0BE954 */
void boss_piece_update(void *work);                                         /* 8C0BE9FC */
void boss_piece_make(Sint32 team, NJS_POINT3 *pt, Sint32 angle, Float speed);   /* 8C0BEB30 */

#endif
