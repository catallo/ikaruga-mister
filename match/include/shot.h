/* shot.h: the ship's shot (match/src/shot.c): its work, and the routines that make and update it. The shot's
   draw (8C088664) is not in this file. */
#ifndef SHOT_H
#define SHOT_H

#include "sdk.h"

/* the shot's work (shot_create_q): 0x64 bytes, its task on list 2 */
typedef struct Shot {
    Uint8 player;                   /* +0x00: the ship it came from (0 or 1: DAT_8c1e7e88) */
    Uint8 frames;                   /* +0x01: frames flown; set to 0 when it hits */
    Uint8 kind;                     /* +0x02: the argument of shot_create_q (0: a shot that stops on a hit) */
    Uint8 hit;                      /* +0x03: set (bits) when a probe of FUN_8c08b1e4 is in something */
    Sint8 left;                     /* +0x04: starts at 1; counted down each frame after a hit */
    Uint8 unk_05[7];
    NJS_POINT3 pos;                 /* +0x0C: where it is (x between -30 and 30, y between -40 and 40) */
    NJS_POINT3 vel;                 /* +0x18: its speed; y is added to pos.y each frame */
    Uint16 hit_mode;                /* +0x24: the hit structure's flags (FUN_8c08a394 sets them; | 0x41) */
    Uint8 draw_flags;               /* +0x26: the flags shot_create_q was given: bit 0 makes the bigger effect */
    Uint8 unk_27[0x3D];
} Shot;

/* the homing laser's work (laser_create): 0x284 bytes, its task on list 2. A ribbon: each frame the head's place is put
   in a ring of 16, and the ribbon's corners (two a ring entry, 1 either side) in pts */
typedef struct Laser {
    Uint8 player;                   /* +0x00: the ship it came from (0 or 1) */
    Uint8 target;                   /* +0x01: the locked target (a number in the hit objects' table), 0xFF none */
    Uint8 dir;                      /* +0x02: the way it is turning: 0 not yet, 1 adds to the heading, 2 subtracts */
    Uint8 state;                    /* +0x03: 0 flying, 1 ended (the head stops), 2 fading */
    Uint8 head;                     /* +0x04: the ring's entry the head is written to (0-15) */
    Sint8 len;                      /* +0x05: how many ring entries the ribbon uses (up to 16); counts down at its end */
    Uint8 life;                     /* +0x06: the ribbon's alpha: 0xFF, 16 less each frame while it fades */
    Uint8 delay;                    /* +0x07: frames (12 at creation) it moves with the ship and looks for a target */
    Sint32 turn;                    /* +0x08: its turning speed (an angle a frame): 0x400 at first, 40 more a frame up to 0x2000 */
    Sint32 heading;                 /* +0x0C: its direction (an angle: 0 is up) */
    Sint32 aim;                     /* +0x10: the direction of its target */
    Float speed;                    /* +0x14: its speed: up by a quarter while it points at the target, else down */
    NJS_POINT3 pos;                 /* +0x18: the head */
    NJS_POINT3 vel;                 /* +0x24: how it moved this frame */
    Uint16 hit_mode;                /* +0x30: the hit structure (FUN_8c08a394), as the shot's at +0x24 */
    Uint8 hit_flags;                /* +0x32: its flags: bit 0 the second player's, bit 1 the colour */
    Uint8 hit_state;                /* +0x33: bit 7 set when it has hit something */
    Uint8 unk_34[9];
    Uint8 target2;                  /* +0x3D: a copy of target */
    Uint8 unk_3e[0x32];
    Float ring[16][2];              /* +0x70: the head's places of the last 16 frames (x, y) */
    NJS_POINT3 pts[33];             /* +0xF0: [0] where it started, then the ribbon's corners (z is -the camera's distance) */
    Float t0;                       /* +0x27C: the texture's first coordinate */
    Float dt;                       /* +0x280: its step each pair of corners */
} Laser;

void shot_update_q(void *work);
void shot_create_q(Sint32 player, Uint32 flags, NJS_POINT3 *pos, NJS_VECTOR *vel, Sint32 kind);
Sint32 angle_diff(Uint32 a, Uint16 b);
void laser_draw(void *work);                    /* 8C088B48 */
void laser_update(void *work);                  /* 8C088D44 */
void laser_create(Float speed, Uint8 player, Uint32 flags, NJS_POINT3 *pos, Sint32 heading);   /* 8C0894CC */

#endif
