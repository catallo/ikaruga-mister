/* orbit.h: the orbiting parts (match/src/orbit.c): an object that circles its parent's place at a radius and an
   angle, follows the parent, then (when the parent is dying) falls away. orbit_make makes one. */
#ifndef ORBIT_H
#define ORBIT_H

#include "sdk.h"

/* the record orbit_make hands to FUN_8c09419c: 0x3c bytes, zeroed in its first 0x18 and with the kind at 0x38 */
typedef struct OrbitRec {
    Uint32 zero[6];                 /* +0x00: zero */
    Float pos[3];                   /* +0x18: a place (orbit_arm_make reads it; not set by orbit_make) */
    Uint8 unk_24[0x14];             /* +0x24: not set by orbit_make */
    Uint8 kind;                     /* +0x38: the kind (orbit_make's first argument) */
    Uint8 angle_hi;                 /* +0x39: orbit_arm_make's start angle, over 256 */
    Uint8 unk_3a[2];
} OrbitRec;

/* an orbit's sub-struct (its pointer at +0x78 of the object) */
typedef struct OrbitSub {
    Uint8 round;                    /* +0x00: the arm's rounds (orbit_arm_update: up to 6) */
    Uint8 unk_01;
    Sint16 counter;                 /* +0x02: frames, up by 1 a frame in state 1; a shot each 0x80 */
    void *parent;                   /* +0x04: the object it follows (orbit_make's second argument) */
    Sint32 angle;                   /* +0x08: its angle about the centre: 0x100 a frame, by its direction bit */
    Float cx, cy, cz;               /* +0x0C +0x10 +0x14: the centre: the parent's place, then moved by the speed */
    Float from[3];                  /* +0x18: where the arm's swing starts (orbit_arm_make: 4 times the record's x ...) */
    Float to[3];                    /* +0x24: where it ends (the record's place) */
    Sint32 swing;                   /* +0x30: the swing's angle, 0 to 0x10000 */
    Float radius;                   /* +0x34: the radius (12.0 at creation) */
    Float speed;                    /* +0x38: the fall's speed: 0 at its start, up to 0.5 */
} OrbitSub;

/* an orbit: its object (the work of the task FUN_8c09419c makes, size 0x7C) */
typedef struct Orbit {
    Uint8 done;                     /* +0x00: 0 until the update finds it (orbit_update returns 1 when set) */
    Uint8 unk_01[3];
    Float x, y, z;                  /* +0x04 +0x08 +0x0C: its place */
    Float dx, dy;                   /* +0x10 +0x14: its move in the last frame */
    Uint32 unk_18;                  /* +0x18: 0 at creation (not read) */
    Sint32 ang[3];                  /* +0x1C: its angles (orbit_arm_update sets x and z) */
    Uint8 unk_28[2];
    Uint8 flags;                    /* +0x2A: bit 0 sets its direction (the angle goes up by 0x100 if set) */
    Uint8 unk_2b[0x3D];
    Uint8 state;                    /* +0x68: 0 follows the parent, 1 follows and fires, 2 falls away */
    Uint8 kind;                     /* +0x69: the object's kind (an orbit has bit 3 set at creation) */
    Uint8 unk_6a[0x0A];
    Sint32 (*update)(void *work);   /* +0x74 */
    OrbitSub *sub;                  /* +0x78 */
} Orbit;

Sint32 orbit_update(void *work);
Sint32 orbit_arm_update(void *work);
Orbit *orbit_arm_make(OrbitRec *rec);
void orbit_place(void *work);
void orbit_make(Uint8 kind, void *parent, Sint32 angle);

#endif
