/* big_boss.h: the big boss (match/src/big_boss.c): the 0x6C4-byte work of big_boss_update (its task on list 3, made by
   big_boss_make, its draw big_boss_draw), whose first word is its core (boss_core.h). It has a hit object at +0x04, its
   state (+0x44) and its three arms (BossArm, boss_arm.h) at +0x9C, +0x1B4 and +0x2CC, its circle at +0x3F4, its area at
   +0x474, its node tree at +0x678 and its six points at +0x67C. Only the fields of the routines of match/src/big_boss.c
   and boss_arm.c are named; the rest is theirs. */
#ifndef BIG_BOSS_H
#define BIG_BOSS_H

#include "sdk.h"
#include "collide.h"
#include "model.h"
#include "ikmath.h"
#include "boss_core.h"
#include "boss_arm.h"

/* the big boss's work: 0x6C4 bytes, with its task header before it */
typedef struct BigBoss {
    BossCore *core;                 /* +0x00: the core it is made for (its owner) */
    HitObj hit;                     /* +0x04: its hit object (team 0x35; kind 0x82 at make) */
    Uint8 state;                    /* +0x44: the update's state */
    Uint8 phase;                    /* +0x45: the update's phase: 0 at make, 1 and 2 after each part of the fight */
    Uint8 flag_46;                  /* +0x46: nonzero: the pieces of the points come out (big_boss_move) */
    Uint8 flag_47;                  /* +0x47: 1 from state 1 on */
    Uint16 timer;                   /* +0x48: frames in the state */
    Uint8 snd_timer;                /* +0x4A: frames left before the MIDI port +0x4C is stopped (state 3 sets 60) */
    Sint8 shot_port;                /* +0x4B: the one-shot sound's port (-1: none) */
    Sint8 snd_port;                 /* +0x4C: a MIDI port (state 3's sound; -1: none) */
    Sint8 midi_port;                /* +0x4D: the MIDI port of the music (-1: none) */
    Uint8 lit[3];                   /* +0x4E: per pair of the six points: nonzero: a piece comes out there */
    Uint8 pad_51[0x54 - 0x51];
    Sint32 ang[3];                  /* +0x54: the three orbs' angles (base angle, less 0x5555 and 0xAAAA) */
    NJS_POINT3 orb[3];              /* +0x60: the three orbs' places (polar_point of 8 round the centre, z zero) */
    Float radius;                   /* +0x84: the swing's radius */
    Float speed;                    /* +0x88: the state 2 and 3 speed (0.035 at most) */
    Float off_x;                    /* +0x8C: the offset of its place in x (radius times the sine of its angle) */
    Float off_z;                    /* +0x90: the offset of its place in z (radius times the cosine) */
    Float zero_94;                  /* +0x94: 0 after the move */
    Sint32 angle;                   /* +0x98: its angle (the move turns it by twice the core's speed) */
    BossArm arms[3];                /* +0x9C, +0x1B4, +0x2CC: the three arms */
    Sint32 turn;                    /* +0x3E4: its turn (njRotateY in its draw) */
    Sint32 pitch;                   /* +0x3E8: the core's offset plus its angle */
    Sint32 base_angle;              /* +0x3EC: minus the core's offset plus its turn */
    Uint8 flag_3f0;                 /* +0x3F0: the arms' task ends when it is clear */
    Uint8 pad_3f1[0x3F4 - 0x3F1];
    Float circle[16][2];            /* +0x3F4: the 16 points of its circle of 45 (x, y), by sine and cosine */
    HitBox area;                    /* +0x474: its area (box_init of the circle), probed by area_add (boss_arms_update) */
    Float arm_pos[3][3];            /* +0x48C: each arm's place on its circle (boss_arms_update) */
    Float arm_src[6][16];           /* +0x4B0: the boxes' sources: the first three for the arms' areas (area_rotate), the
                                       next three for their boxes (box_init): eight points (x, y) each */
    HitBox arm_box[3];              /* +0x630: each arm's area (box_init from arm_src; turned by the boss's angle) */
    ModelNode *nodes;               /* +0x678: its model's nodes (model_nodes_open 0x20002) */
    NJS_POINT3 pts[6];              /* +0x67C: six points, each its place by point_to_field of (0, -33, 0) (big_boss_point) */
} BigBoss;

void big_boss_point(BigBoss *b, Sint32 i);              /* 8C0BD3B8 */
void big_boss_arm_step(BigBoss *b, BossArm *a);         /* 8C0BD2F4 */
void big_boss_move(BigBoss *b);                         /* 8C0BD64C */
void big_boss_draw(void *work);                         /* 8C0BD49C: the work's draw */
void big_boss_update(void *work);                       /* 8C0BD900: the work's update (list 3) */
void big_boss_make(BossCore *core);                     /* 8C0BE04C: makes the big boss for a core */

#endif
