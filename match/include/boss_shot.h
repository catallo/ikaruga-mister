/* boss_shot.h: a shot of the big boss's ring (match/src/boss_shot.c): a sprite that flies out along the ring's heading from the
   ring's place, its hit object on list 4. It ends when it hits the boss's centre (big_boss_near), when its ring ends, or when
   its object is hit. */
#ifndef BOSS_SHOT_H
#define BOSS_SHOT_H

#include "sdk.h"
#include "collide.h"

/* a shot's work: 0x8C bytes, its task header before it */
typedef struct BossShot {
    NJS_POINT3 pos;                 /* +0x00: its place (boss_shot_place sets its x and y from its speed) */
    Float depth;                    /* +0x0C: its depth (1.0004 at make), for sprite_draw_here_z */
    NJS_POINT3 vel;                 /* +0x10: its velocity: zero at make */
    Uint8 pad_1c[4];
    HitObj obj;                     /* +0x20: its hit object (team from the make's kind; hit points 1) */
    Uint16 timer;                   /* +0x60: frames it has lived */
    Uint8 pad_62[2];
    Sint32 sprite;                  /* +0x64: its sprite id: 0x11000 plus its frame */
    Uint8 frame;                    /* +0x68: its frame, 0 to 7 (the sprite animates every other frame) */
    Uint8 pad_69[3];
    void *owner;                    /* +0x6C: the ring it came from (its task's dying byte is at -0x17) */
    NJS_POINT3 *place;              /* +0x70: the ring's place */
    Sint32 *heading;                /* +0x74: the ring's heading */
    NJS_POINT2 scale;               /* +0x78: its scale (1.25, 0.325), set on the animation frames */
    Float accel;                    /* +0x80: the change of its speed each frame (0.25 from the ring) */
    Float speed;                    /* +0x84: its speed out along its heading (0 at make) */
    Uint8 pad_88[4];
} BossShot;

Sint32 big_boss_near(Float *pt);                                            /* 8C0BE6B4 */
void boss_shot_place(BossShot *s);                                          /* 8C0BE6D8 */
void boss_shot_draw(void *work);                                            /* 8C0BE620 */
void boss_shot_update(void *work);                                          /* 8C0BE744 */
void boss_shot_make(Sint32 team, void *owner, NJS_POINT3 *place, Sint32 *heading, Float accel);   /* 8C0BE888 */

#endif
