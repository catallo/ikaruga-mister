/* boss_core.h: the core of the boss whose wheel (boss_wheel.h) turns round it: the work (0x380 bytes, a task on list 0,
   made by boss_core_make in match/src/boss_core.c; its update is FUN_8c0b8554, its draw FUN_8c0b8380). Only the fields
   the make and the counter (boss_count_update) read are named; the rest is the update's own. */
#ifndef BOSS_CORE_H
#define BOSS_CORE_H

#include "sdk.h"
#include "model.h"

/* the boss core's work: 0x380 bytes, with its task header before it */
typedef struct BossCore {
    Float pos[3];                   /* +0x00: x (the sine swing), y, z (22.5 at make) */
    Sint32 unk_0c;                  /* +0x0C: 0 at make */
    Sint32 unk_10;                  /* +0x10: 0 at make */
    Sint32 unk_14;                  /* +0x14: 0 at make */
    Uint8 unk_18[4];                /* +0x18 */
    Uint8 state;                    /* +0x1C: the update's state (0 at make, counted up by its steps) */
    Uint8 pad_1d[3];
    Sint32 angle;                   /* +0x20: the angle (the wheel's state machine reads it as an integer) */
    Uint8 unk_24[2];                /* +0x24 */
    Uint8 flag_26;                  /* +0x26: 1 at make, before the wheel is made */
    Uint8 flag_27;                  /* +0x27: 1 at make, after the wheel is made */
    Uint8 count;                    /* +0x28: the counter boss_count_update makes 0 to 4 */
    Uint8 flag_29;                  /* +0x29: 1 at make */
    Uint8 unk_2a;                   /* +0x2A: 0 at make */
    Uint8 unk_2b;                   /* +0x2B: 0 at make */
    Uint8 unk_2c;
    Uint8 flag_2d;                  /* +0x2D: 0 at make; set when the core's steps begin */
    Uint8 unk_2e[2];
    Uint8 pad_30[4];
    Sint32 unk_34;                  /* +0x34: 0 at make */
    ModelNode *nodes;               /* +0x38: model_nodes_open(0x20001): the core's model, its hooks set at make */
    Uint8 unk_3c;
    Uint8 unk_3d;                   /* +0x3D: 0 at make */
    Uint8 unk_3e;                   /* +0x3E: 0 at make */
    Uint8 unk_3f;
    Uint8 unk_40;                   /* +0x40: 0xFF at make */
    Uint8 unk_41;                   /* +0x41: 0 at make */
    Uint8 pad_42[0x336];            /* +0x42 .. +0x377 */
    Float unk_378;                  /* +0x378: 0 at make */
    Float unk_37c;                  /* +0x37C: 0 at make */
} BossCore;

void boss_core_make(void);             /* 8C0B91C0: makes the boss core (task list 0, work 0x380) */
void boss_count_update(void *work);     /* 8C0B84DC: the core's counter (task list 3) */
void boss_count_make(BossCore *core);   /* 8C0B852C: makes the counter for a core */

#endif
