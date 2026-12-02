/* seeker.h: the homing orb (match/src/seeker.c): an enemy shot that curves in on the nearer ship, a task on list 4
   with a hit object the ship's bullet-absorbing touches (power_add) */
#ifndef SEEKER_H
#define SEEKER_H

#include "sdk.h"
#include "collide.h"

/* a seeker's work: 0xA0 bytes after the task header (seeker_create) */
typedef struct Seeker {
    Uint8 unk_00;
    Uint8 state;                    /* +0x01: 0 slows to its low speed, 1 chases the ship, 2 fades out (a hit, or the stage flag) */
    Uint8 trail;                    /* +0x02: 100 at creation; up by 5 a frame to 0xFA: the life of the puff it leaves */
    Uint8 alpha;                    /* +0x03: 0xFF; down by 0x20 a frame in state 2, which ends at 0x20 or less */
    Uint8 ship;                     /* +0x04: the ship it chases (the nearer at creation) */
    Uint8 unk_05[3];
    NJS_POINT3 pos;                 /* +0x08: where it is; it ends outside 32.5 by 42.5 */
    Float scale[2];                 /* +0x14: its sprite's size (1.25 to 1.5 flickering; down by 0.05 a frame in state 2) */
    Float glow[2];                  /* +0x1C: the glow's size: scale times 1.2 to 1.325 */
    Sint32 angle_draw;              /* +0x24: minus the angle: the sprite's turn */
    Sint32 angle;                   /* +0x28: its heading (creation's last argument); it turns toward the ship */
    Float speed;                    /* +0x2C: its speed; toward speed_lo or speed_hi */
    NJS_POINT3 step;                /* +0x30: its move this frame (speed at the angle; z unused) */
    Sint32 turn;                    /* +0x3C: how far it may turn a frame: up 0x20 to turn_max in its first 75 frames, then down */
    Sint32 turn_max;                /* +0x40: creation's turn argument */
    Float speed_lo;                 /* +0x44: its speed while it turns hard (more than 0x400 off the ship) */
    Float speed_hi;                 /* +0x48: its speed while it heads for the ship */
    Float ship_pos[3];              /* +0x4C: where it takes the ship to be: follows the ship's place by 5% a frame */
    HitObj hit;                     /* +0x58: its hit object (team 0x11 or 0x22, hp 5, power 1) */
    Uint32 sprite;                  /* +0x98: its sprite (0x10900 flying; 0x10604 + 0 to 3 in a hit or fading) */
    Uint16 age;                     /* +0x9C: frames in state 1 */
    Uint8 unk_9e[2];
} Seeker;

void seeker_update(void *work);
void seeker_draw(void *work);
void seeker_create(Float speed_lo, Float speed_hi, Float speed, Uint8 alt, NJS_POINT3 *pos, Sint32 turn_max, Sint32 angle);
void seeker_create_a(Float speed, Uint8 alt, NJS_POINT3 *pos, Sint32 angle);

#endif
