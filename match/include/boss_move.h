/* boss_move.h: the stage boss's moving parts (match/src/boss_move.c): the path point, the swing's matrix and the
   timer that sends the boss on to its next part. The boss's work is the 0xE4 task of FUN_8c098B48 (not named). */
#ifndef BOSS_MOVE_H
#define BOSS_MOVE_H

#include "sdk.h"

/* the boss's work, as far as boss_move.c uses it */
typedef struct BossMove {
    Uint8 unk_00[0x14];
    Float height;                   /* +0x14: set by boss_pose_init from the stage's values (20 - a value - 5) */
    Uint8 unk_18[0x0C];
    Sint32 ang_x;                   /* +0x24: the negated stage value (boss_pose_init) */
    Sint32 ang_y;                   /* +0x28 */
    Sint32 ang_z;                   /* +0x2C */
    Uint8 unk_30[0x60];
    Sint32 phase;                   /* +0x90: the swing's angle: from 0 up (0x8000 is a turn of the swing) */
} BossMove;

/* a boss timer's work (boss_pose_timer_make): the boss, the kind it moves on with, the time it waits for */
typedef struct BossTimer {
    BossMove *boss;                 /* +0x00 */
    Uint8 kind;                     /* +0x04 */
    Float time;                     /* +0x08: the boss's height (+0x14) is compared with it */
} BossTimer;

void boss_path_point(Float t, Float *out);
void boss_swing_rot(BossMove *b);
void boss_swing_move(BossMove *b);
void boss_pose_init(BossMove *b);
void boss_pose_timer_update(void *work);
void boss_pose_timer_make(BossMove *boss, Sint32 kind, Float time);

#endif
