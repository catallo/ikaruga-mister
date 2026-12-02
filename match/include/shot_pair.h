/* shot_pair.h: a pair of shots that rise (match/src/shot_pair.c): two hit boxes, each with its place, and a model kind. */
#ifndef SHOT_PAIR_H
#define SHOT_PAIR_H

#include "sdk.h"
#include "collide.h"

/* the record a pair is made from (0x40 bytes, the caller's init struct) */
typedef struct ShotSrc {
    Float x, y, z;                  /* +0x00: the place; y is the height the pair starts at */
    Sint32 unk_0c;                  /* +0x0C: 0 */
    Sint32 unk_10;                  /* +0x10: 0 */
    Sint32 unk_14;                  /* +0x14: 0 */
    Float a;                        /* +0x18: the first shot's x */
    Float b;                        /* +0x1C: the second shot's x */
    Float unk_20[6];                /* +0x20 .. +0x37: 0 */
    Uint8 kind;                     /* +0x38: the model (1 to 4; 0: not drawn) */
    Uint8 unk_39[7];                /* +0x39 .. +0x3F: 0 */
} ShotSrc;

/* the pair's work (0x4C bytes) */
typedef struct ShotPair {
    Uint8 kind;                     /* +0x00: the model: its table entry kind - 1 (0: not drawn) */
    Uint8 unk_01[3];
    Float x1;                       /* +0x04: the first shot's x */
    Float y1;                       /* +0x08: its height: up by DAT_8c200df4 a frame */
    Sint32 unk_0c;                  /* +0x0C: 0 */
    Float x2;                       /* +0x10: the second shot's x */
    Float y2;                       /* +0x14: its height */
    Sint32 unk_18;                  /* +0x18: 0 */
    HitBox box1;                    /* +0x1C: the first shot's area (box_init, 4 points) */
    HitBox box2;                    /* +0x34: the second's */
} ShotPair;

void shot_pair_draw(void *work);                                /* 8C0AE520 */
void shot_pair_step(void *work);                                /* 8C0AE5BC */
void shot_pair_spawn(void (*update)(void *), ShotSrc *src); /* 8C0AE61C */
void shot_pair_make(ShotSrc *src);                             /* 8C0AE6A8 */
void shot_pair_limit_step(void *work);                          /* 8C0AE6BC */
void shot_pair_limit_make(ShotSrc *src);                   /* 8C0AE6F4 (not in functions.tsv) */
void shot_pair_fire(Sint32 kind, Float *vec, Float a, Float b); /* 8C0AE708 */

#endif
