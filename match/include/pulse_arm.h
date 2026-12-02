/* pulse_arm.h: the pulsing arms (match/src/pulse_arm.c): a part (part_make) on list 3 with its work 0x13C and the room
   past it (its extra, at +0x138); made by pulse_arm_make from a spec, its step is pulse_arm_step (set by the spec's maker),
   its update (FUN_8c0bf2c0, not named yet) and its draw pulse_arm_draw: a model at its place and two flash sprites that
   pulse at their matrices. */
#ifndef PULSE_ARM_H
#define PULSE_ARM_H

#include "sdk.h"
#include "collide.h"

/* the arm's extra (the room past its work, at +0x138): what the spec's maker sets */
typedef struct PulseExtra {
    Uint8 side;                     /* +0x00: the spec's side: 0 flies to -x in the step's state 2 (the arm waits), else not */
    Uint8 unk_01;
    Sint16 unk_02;                  /* +0x02: 0 at the spec's make */
    Sint16 timer;                   /* +0x04: frames to wait in state 0 (the spec's byte) */
    Float step;                     /* +0x08: the spec's place step: (spec +0x1C - spec +0x18) / 64 */
    Sint32 angle;                   /* +0x0C: the state 1 angle: 0x200 a frame, to 0x8000 */
    Float amp;                      /* +0x10: the amplitude of the rotation (state 2) */
    Float z;                        /* +0x14: the depth the arm had when state 0 ended */
} PulseExtra;

/* an arm's work (0x13C bytes, its task header before it, list 3) */
typedef struct PulseArm {
    Uint8 dead;                     /* +0x00: the model's motion result (a non-zero: culled, the step ends) */
    Uint8 unk_01[3];
    NJS_POINT3 pos;                 /* +0x04: its place */
    NJS_POINT3 vel;                 /* +0x10: its speed a frame (x, y, z) */
    Uint8 unk_1c[4];                /* +0x1C */
    Sint32 rot_y;                   /* +0x20: its Y angle */
    Sint32 rot_z;                   /* +0x24: its Z angle */
    HitObj hit;                     /* +0x28: its hit object (made by part_make; its team at +0x2A) */
    Uint8 state;                    /* +0x68: the step's state: 0 waits, 1 turns, 2 pushed, else nothing */
    Uint8 flags;                    /* +0x69: 1 at its making */
    Uint8 motion;                   /* +0x6A: its model's motion (0) */
    Uint8 unk_6b;
    Uint8 unk_6c[4];                /* +0x6C to +0x6F: 0 at the make */
    Float frame;                    /* +0x70: its model's motion frame (0 at the make) */
    Uint8 hold;                     /* +0x74: 1 in state 0, 0 when state 2 starts */
    Uint8 tick;                      /* +0x75: the update's frame count in a motion */
    Uint8 count;                    /* +0x76: nonzero: the step's state 2 shrinks the speed (0.975 a frame); the update's shots left */
    Uint8 unk_77;
    NJS_POINT3 pts[4];              /* +0x78: four points the update turns (njCalcPointEx) from DAT_8c0f6c24: the shots' places */
    Uint8 sprite_a;                 /* +0xA8: the low byte of draw_color_a for the first flash */
    Uint8 sprite_b;                 /* +0xA9: the same for the second */
    Uint8 unk_aa[2];
    Float size_a;                   /* +0xAC: the first flash's size (drawn when above 0; 0 at the make) */
    Float size_b;                   /* +0xB0: the second's */
    Float mat_a[16];                /* +0xB4: its matrix at the first flash (njGetMatrix) */
    Float mat_b[16];                /* +0xF4: its matrix at the second flash (njGetMatrix) */
    Sint32 (*step)(void *work);     /* +0x134: pulse_arm_step, set by the spec's maker */
    PulseExtra *extra;              /* +0x138: the room past the work */
} PulseArm;

void pulse_arm_update(void *work);                  /* 8C0BF2C0 */
void pulse_arm_draw(void *work);                    /* 8C0BF070 */
Sint32 pulse_arm_step(void *work);                  /* 8C0BF9A8 */
PulseArm *pulse_arm_make(void *parent, Uint32 room); /* 8C0BF8D8 */

#endif
