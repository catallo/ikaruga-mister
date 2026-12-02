/* spin_fx.h: a sprite that turns about its owner (spin_update, work 0x40, list 4; its draw is beam_fx.h's spin_draw,
   8C08D610), and the creators for it (match/src/spin_fx.c) */
#ifndef SPIN_FX_H
#define SPIN_FX_H

#include "sdk.h"

typedef struct Spin {
    Uint8 grow;                     /* +0x00: up by 4 a frame to 200 (the draw's alpha) */
    Uint8 flags;                    /* +0x01: bit 0: the offset is in y (else in z); bit 1, bit 2: the draw's (colour, turn) */
    Uint8 unk_02[2];
    Uint8 *stop;                    /* +0x04: 0, or a byte that ends the effect when it is not 0 */
    Sint32 ax, ay, az;              /* +0x08, +0x0C, +0x10: its angles (az at random, then up by daz a frame) */
    Sint32 daz;                     /* +0x14: random, -0x80 to 0x7F */
    void *owner;                    /* +0x18: the task's work whose ending ends this one */
    Float offset;                   /* +0x1C: the place along y or z the sprite is turned about */
    Float life;                     /* +0x20: starts at 1.0, up by rate a frame, the effect ends when it is not above 0 */
    Float rate;                     /* +0x24: random * 0.005 - the creator's decay: usually negative */
    NJS_POINT3 pos;                 /* +0x28: where the turned sprite is (translation_rot) */
    Float scale_a;                  /* +0x34 */
    Float scale_b;                  /* +0x38: the same value, near the creator's scale */
    void *matrix;                   /* +0x3C: the matrix it is drawn in (njSetMatrix) */
} Spin;

void spin_update(void *work);
Spin *spin_create(Sint32 flags, Float offset, Float decay, Float scale, void *owner, Uint8 *stop, void *matrix,
                  Sint32 ax, Sint32 ay);
void spin_create_for(Uint8 player, Float offset, Float decay, Float scale, void *owner, Uint8 *stop,
                     void *matrix, Sint32 ax, Sint32 ay);

#endif
