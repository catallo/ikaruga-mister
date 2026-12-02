/* stage4_arm.h: a stage 4 part's arm (match/src/stage4_arm.c): the bar that grows out of a part along x, each arm a task on
   list 3 with an 0x88-byte work (its header before it). stage4_arm_make makes one; stage4_arm_update grows it, aims it at
   the ship and fires its wisps and pieces; stage4_arm_draw draws it in the part's matrix; stage4_arm_init is its node
   tree's start hook; stage4_arm_burst is its end burst. */
#ifndef STAGE4_ARM_H
#define STAGE4_ARM_H

#include "sdk.h"
#include "collide.h"
#include "model.h"
#include "stage4_set.h"

/* an arm (the work of stage4_arm_update, 0x88 bytes) */
typedef struct Stage4Arm {
    Uint8 drawn;                    /* +0x00: the model draw's result (obj_model_draw_nodes) */
    Uint8 unk_01[3];
    NJS_POINT3 pos;                 /* +0x04: its place (point_to_field of 8C0F6A98 in the part's matrix, z zero) */
    NJS_POINT3 vel;                 /* +0x10: its velocity: x is -0.1 or 0.1 at make (its burst takes it) */
    Sint32 unk_1c;                  /* +0x1C: zero at make, not read */
    Sint32 angle;                   /* +0x20: its turn: 0x8000 at make; aim_turn_to turns it toward the ship */
    Sint32 unk_24;                  /* +0x24: zero at make, not read */
    HitObj hit;                     /* +0x28: its hit object (obj_make: team 0x35 or 0x36, hp 8, power 1) */
    Stage4Part *part;               /* +0x68: the part it grows from */
    ModelNode *nodes;               /* +0x6C: its node tree (model_nodes_open 0x20007) */
    Uint8 unk_70;                   /* +0x70: zero at make */
    Uint8 flag;                     /* +0x71: 0 grows (its length up, the part's +0x44 raised); else shrinks (+0x48 lowered) */
    Uint8 active;                   /* +0x72: 1 while its length is between 5 and 49: then it is hit and fires */
    Uint8 unk_73;
    Float len;                      /* +0x74: its length along x: 0 at make if flag is 0, else 54 */
    Sint16 timer;                   /* +0x78: frames to its next shot (zero at make) */
    Uint8 unk_7a[2];
    NJS_POINT3 aim;                 /* +0x7C: its aim point (point_to_field of 8C0F6A8C, z zero) */
} Stage4Arm;

void stage4_arm_make(Stage4Part *part, Uint8 side, Uint8 flag);   /* 8C0BCEF8: makes an arm of a part */
void stage4_arm_update(void *work);                              /* 8C0BCD44: the arm's update */
void stage4_arm_draw(void *work);                                /* 8C0BCC18: the arm's draw */
void stage4_arm_init(void *work);                                /* 8C0BCBC8: the arm's start hook */
void stage4_arm_burst(void *work);                               /* 8C0BCB78: the arm's burst at its end */

#endif
