/* ring_part.h: the object that carries a ring of spokes (match/src/ring_part.c): its init (ring_part_init, two
   orbits from orbit_make) and its start (ring_part_start, an orbit_ring from a start and an end). */
#ifndef RING_PART_H
#define RING_PART_H

#include "sdk.h"

/* the object that carries the ring (task work 0x1C8, made by FUN_8c09744c; its update at 8C0971D4 calls the routine kept
   in +0x1B8): the fields the ring routines use. Its ring is an orbit ring (orbit_ring.h): +0xC0 points at its place. */
typedef struct RingPart {
    Uint8 done;                     /* +0x00: not 0: the object is gone (its model's result) */
    Uint8 unk_01[3];
    NJS_POINT3 pos;                 /* +0x04: its place */
    Uint8 unk_10[0x10];
    Sint32 rot_y;                   /* +0x20: turned about Y (by speed a frame) */
    Sint32 rot_z;                   /* +0x24: and about Z */
    Uint8 unk_28[2];
    Uint8 kind;                     /* +0x2A: bit 0 picks the colour bit of what it makes (7, 4 / 0x11, 0x22) */
    Uint8 unk_2b[0x68 - 0x2B];
    Uint8 mode;                     /* +0x68: set by ring_part_init (0) and ring_part_start (1) */
    Uint8 state;                    /* +0x69: the routine's state */
    Uint8 sub;                      /* +0x6A: counts the bursts */
    Uint8 beam_stop;                /* +0x6B: the long beam's stop byte (0x80 ends it) */
    Uint8 big;                      /* +0x6C: ring_part_init: the count is 0x120, not 0x60 */
    Sint8 port_shot;                /* +0x6D: the one-shot sound's port (-1: none) */
    Sint8 port_midi;                /* +0x6E: the sound's port */
    Uint8 unk_6f;
    Uint32 timer;                   /* +0x70: frames in the state */
    Sint32 turn;                    /* +0x74: the angle that moves it from its start to the ring's place */
    Sint32 speed;                   /* +0x78: its turn about Y a frame */
    Sint32 step;                    /* +0x7C: the turn's step a frame (0x60 or 0x120) */
    Uint8 unk_80[0x98 - 0x80];
    NJS_POINT3 start;               /* +0x98: where it starts */
    Uint8 unk_a4[0xB9 - 0xA4];
    Uint8 hold;                     /* +0xB9: the frames it waits once there */
    Uint8 unk_ba[0xC0 - 0xBA];
    Float *ring;                    /* +0xC0: the ring's place (OrbitRing pos): three floats */
    Uint8 unk_c4[4];
    NJS_POINT3 arm[19];             /* +0xC8: its places for what it makes (the first four: the bolts; 4 to 18: the wisps) */
    Float climb;                    /* +0x1AC: its speed once it leaves */
    Float length;                   /* +0x1B0: the beam's length (pair_fx.h) */
    Sint32 angle;                   /* +0x1B4: the beam's first sprite's angle */
    void (*update)(void *obj);      /* +0x1B8 */
    void *orbit_ring;               /* +0x1BC: the orbit ring (ring_part_start) */
} RingPart;

void ring_part_init(void *obj);
void ring_part_start(void *obj);
void ring_part_burst(void *obj);
void ring_part_beam(void *obj);

#endif
