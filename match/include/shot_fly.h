/* shot_fly.h: the shots' pieces and flying shots (match/src/shot_fly.c). A shot's spec (what a ship's shot is
   made from, 8C0A715C, 7464, 76DC) has its flags at +0x38 (bit 0: the side, bits 1-2: the mode), its kind at +0x39
   and +0x3A, its y at +0x04, its speed at +0x18 and +0x1C. A piece (a 6DF8 task, work 0xF4 + extra) moves by its
   velocity at +0x10 (x, y, z at +0x10, +0x14, +0x18) and ends when it has left the field, its update at +0xAC. */
#ifndef SHOT_FLY_H
#define SHOT_FLY_H

#include "sdk.h"

void *piece_make(void *spec, Sint32 extra);         /* 8C0A6DF8 */
Sint32 piece_move(void *work);                      /* 8C0A6F68 */
void *piece_make_fly(void *spec);                   /* 8C0A6FC0 */
void *piece_make_glow(void *spec, Uint8 glow);      /* 8C0A700C */
void shot_fly_make(void *spec);                     /* 8C0A715C */
void shot_fly_update(void *work);                   /* 8C0A7060 */
void *shot_flares_make(void *spec);                 /* 8C0A7464 */
void *piece_make_fall(void *spec);                  /* 8C0A76DC */
Sint32 piece_fall(void *work);                      /* 8C0A76C0 */

#endif
