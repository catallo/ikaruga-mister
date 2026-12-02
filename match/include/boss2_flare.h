/* boss2_flare.h: a flare of the second boss (match/src/boss2_flare.c): a sprite set at one of the boss's points that
   fades in, holds about a second and fades out, its size shrinking to 1. Made by boss2_flare_create (task
   boss2_flare_update, draw boss2_flare_draw, work 0x1C, list 4). */
#ifndef BOSS2_FLARE_H
#define BOSS2_FLARE_H

#include "sdk.h"

typedef struct Boss2Flare {
    NJS_POINT3 pos;                 /* +0x00: its place (the boss's point it is made at) */
    Uint16 timer;                   /* +0x0C: the frames of the hold */
    Uint8 state;                    /* +0x0E: 0 fades in, 1 holds until the timer passes 60, 2 fades out and ends */
    Uint8 alpha;                    /* +0x0F: the byte put in draw_color_a's top byte */
    Uint8 kind;                     /* +0x10: 0 or 1: which pair of sprites */
    Uint8 unk_11[3];
    Float size;                     /* +0x14: the sprite's size (2.0 down to 1.0), also the sprite's scale */
    Float size_out;                 /* +0x18: the size, copied each frame it shrinks */
} Boss2Flare;

void boss2_flare_update(void *work);            /* 8C0A5450 */
void boss2_flare_draw(void *work);              /* 8C0A5344 */
void boss2_flare_create(Uint8 kind, NJS_POINT3 *pos);   /* 8C0A54E0 */
Sint32 boss2_mix(Float t);                      /* 8C0A5544 */

#endif
