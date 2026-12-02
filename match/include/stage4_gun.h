/* stage4_gun.h: stage 4's guns (match/src/stage4_gun.c): the guns on a part's two sides, each a task on list 3 with
   a 0x8C-byte work (its header before it). stage4_gun_make makes one: its hit object (team 0x35 or 0x36, hp 120,
   power 1) and its node tree (model 0x20005). stage4_gun_update aims it at the ship, fires its bursts and ends it
   when its hit points are out; stage4_gun_draw draws it in the part's matrix. */
#ifndef STAGE4_GUN_H
#define STAGE4_GUN_H

#include "sdk.h"
#include "collide.h"
#include "model.h"
#include "stage4_set.h"

/* a gun (the work of stage4_gun_update, 0x8C bytes) */
typedef struct Stage4Gun {
    Uint8 drawn;                    /* +0x00: the model draw's result (obj_model_draw_nodes_motion) */
    Uint8 unk_01[3];
    NJS_POINT3 pos;                 /* +0x04: its place (its z goes up by 10 a frame when it is killed) */
    NJS_POINT3 vel;                 /* +0x10: its velocity: zero at make */
    Sint32 unk_1c;                  /* +0x1C: zero at make, not read */
    Sint32 angle;                   /* +0x20: its turn: 0x8000 at make; aim_turn_to turns it toward the ship */
    Sint32 unk_24;                  /* +0x24: zero at make, not read */
    HitObj hit;                     /* +0x28: its hit object (obj_make); its hit points are at +0x30 */
    Stage4Part *part;               /* +0x68: the part it hangs from */
    ModelNode *nodes;               /* +0x6C: its node tree (model_nodes_open 0x20005) */
    Uint8 index;                    /* +0x70: 0 or 1: which gun of the part (its matrix, its draw flag) */
    Uint8 counted;                  /* +0x71: 1 once it has been counted in the part's +0x41 */
    Uint8 fired;                    /* +0x72: motion_step's answer: 1 while its motion has not ended */
    Uint8 motion;                   /* +0x73: its motion number (0 for index 0, 1 for index 1) */
    Sint16 timer;                   /* +0x74: frames to its next burst */
    Uint8 unk_76[2];
    Float frame;                    /* +0x78: its motion's frame */
    Sint32 count;                   /* +0x7C: how many times it has fired its motion (up to 24) */
    NJS_POINT3 off;                 /* +0x80: the offset of its bursts from its place (aim_turn_to's pos) */
} Stage4Gun;

void stage4_gun_make(Stage4Part *part, Sint32 side, Sint32 index);  /* 8C0BC660: makes a gun */
void stage4_gun_update(void *work);                                 /* 8C0BC2E0: the gun's update */
void stage4_gun_draw(void *work);                                   /* 8C0BC204: the gun's draw */

#endif
