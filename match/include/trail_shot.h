/* trail_shot.h: a shot that trails puffs (match/src/trail_shot.c): a task on list 4 (work 0x94) with a hit object
   the ship's bullet-absorbing touches; it curves toward the nearer ship (aim_turn), leaves shrinking puffs behind it
   as it flies, and fades out once it is hit or the stage says so. trail_shot_create makes one. */
#ifndef TRAIL_SHOT_H
#define TRAIL_SHOT_H

#include "sdk.h"
#include "collide.h"

/* a trail shot's work: 0x94 bytes, after the task header (trail_shot_create). Its hit object at +0x4C: its team at
   +0x4E (bit 0 picks the bank of the sprites), its flag at +0x4F (a touch sets it: bit 3 is the ship), its hit
   points at +0x54 (0: it fades). */
typedef struct TrailShot {
    Uint8 unk_00;                   /* +0x00: not used */
    Uint8 state;                    /* +0x01: 0 slows its scale to the target, 1 turns toward the ship, 2 fades out */
    Uint8 life;                     /* +0x02: the puff's life: up 5 a frame (to 0xFA), given to puff_shrink_create */
    Uint8 colour;                   /* +0x03: the colour the draw gives (0xFF when made; down 0x20 a frame when fading) */
    Uint8 player;                   /* +0x04: the ship it follows (aim_player_index at creation) */
    Uint8 unk_05[3];                /* +0x05: not used */
    NJS_POINT3 pos;                 /* +0x08: where it is */
    NJS_POINT2 scale;               /* +0x14: its sprite's scale (1.25 when made; down 0.05 a frame when fading) */
    NJS_POINT2 scale2;              /* +0x1C: the second sprite's scale (the scale times a random 1.2 to 1.325) */
    Sint32 draw_angle;              /* +0x24: the draw's angle: rand16 when made, then minus its heading */
    Sint32 heading;                 /* +0x28: its angle (the create's last argument; turned by aim_turn) */
    Float scale_to;                 /* +0x2C: the scale it heads for (the create's first float; 0.005 a frame to it) */
    NJS_POINT3 step;                /* +0x30: the place it moves by a frame (polar_point of its heading) */
    Sint32 speed;                   /* +0x3C: its turn step (0 when made; up by 12 to 0x1C0 for 60 frames, then down) */
    NJS_POINT3 ship;                /* +0x40: the place of the ship it follows (lerped 5% a frame) */
    HitObj hit;                     /* +0x4C: its hit object (obj_init: team 0x11 or 0x22, hp 5, power 1) */
    Sint32 sprite;                  /* +0x8C: the sprite's id (0x10900, or 0x10604 with frame bits) */
    Uint16 count;                   /* +0x90: the frames flown (counts up) */
} TrailShot;

void trail_shot_update(void *work);
void trail_shot_draw(void *work);
void trail_shot_create(Float scale, Uint8 kind, Float *pos, Sint32 ang);

#endif
