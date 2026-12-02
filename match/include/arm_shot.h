/* arm_shot.h: the boss's arm shot (match/src/arm_shot.c): a task on list 3 (work 0x94) with a hit object, made by
   the first stage's boss (arm_shot_create). It leaves its boss on an arc (its place sweeps from its start to its end),
   then falls, turns toward the ship (aim_turn_to), and throws wisp shots while its owner's flag says so; it blows up
   when its hit points are gone or its owner's flag 0x80 is set. Its draw is boss1_arm_draw (8C09C1D4). */
#ifndef ARM_SHOT_H
#define ARM_SHOT_H

#include "sdk.h"
#include "collide.h"

/* an arm shot's work: 0x94 bytes, after the task header (arm_shot_create) */
typedef struct ArmShot {
    Uint8 state;                    /* +0x00: 0 on the arc (sweeps from start to end), 1 turns toward the ship, 2 falls */
    Uint8 done;                     /* +0x01: 1 ends it (in state 2) */
    Uint8 side;                     /* +0x02: the create's side (its low bit picks the wisps' team and the spread); up by 1 a frame */
    Uint8 unk_03;                   /* +0x03: not used */
    Uint8 *owner;                   /* +0x04: the boss's flag byte: bit 0 fires a wisp (cleared then), bit 6 makes it fall, bit 7 blows it up */
    NJS_POINT3 pos;                 /* +0x08: where it is */
    Sint32 rot_a;                   /* +0x14: its angle (0x4000 when made) */
    Sint32 heading;                 /* +0x18: its aim (0x8000 when made; turned toward the ship in state 1) */
    Sint32 rot_b;                   /* +0x1C: its spin (0 when made, up by its spin each frame) */
    Sint32 step;                    /* +0x20: the step its aim turns by (0 when made; up by 8 to 0x40) */
    NJS_POINT3 vel;                 /* +0x24: its speed along the arc (set by the sweep); x moves it in state 2 */
    NJS_POINT3 start;               /* +0x30: the place the arc starts at (the create's place) */
    NJS_POINT3 end;                 /* +0x3C: the place the arc ends at (the create's direction) */
    Sint32 t;                       /* +0x48: the arc's angle: up by 0x100 a frame to 0x4000 (0 when made) */
    Sint32 spin;                    /* +0x4C: the spin added to rot_b (0x1000 when made, down by 0x20 to 0x200) */
    Float fall;                     /* +0x50: the sideways drift in state 2 (0 when made; 0.025 a frame up to 0.5) */
    HitObj hit;                     /* +0x54: its hit object (obj_make: team 0x35 or 0x36, hp 0xF0, power 1); kind &= ~0x82 at the arc's end */
} ArmShot;

void arm_shot_update(void *work);
void arm_shot_create(Uint8 *flag, NJS_POINT3 *pos, NJS_POINT3 *dir, Uint8 side);

#endif
