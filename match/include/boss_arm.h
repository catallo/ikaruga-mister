/* boss_arm.h: the three arms of the big boss (match/src/boss_arm.c). The boss is the 0x6C4-byte work of 8C0BD900 (made by
   8C0BE04C), whose first word is its owner. Its arms are at +0x9C, +0x1B4 and +0x2CC; each arm has four pieces (hit
   objects), which its draw shows one by one as they are lost, and its own area (at +0x630 + 0x18 n) and source box (+0x4B0
   + 0x40 n), turned by the boss's angle. boss_arms_update is the task (list 1) that places the three arms round the boss. */
#ifndef BOSS_ARM_H
#define BOSS_ARM_H

#include "sdk.h"
#include "area.h"
#include "collide.h"

/* an arm (0x118 bytes, in the boss's work) */
typedef struct BossArm {
    Uint8 count;                    /* +0x00: how many of its pieces are gone (0 to 4); the draw shows count + 1 (up to 3) */
    Uint8 unk_01[3];
    Float unk_04;                   /* +0x04: 0 at make */
    Sint32 angle[4];                /* +0x08: each piece's turn about X (0 at make; the draw's njRotateX) */
    HitObj piece[4];                /* +0x18: each piece's hit object (obj_make: team 0x35 or 0x36 for even or odd, hp 0x50,
                                       power 1); its kind 0x82 at make */
} BossArm;

void boss_arms_update(void *work);                  /* 8C0BD010: the arms' task: places the three arms, ends with the boss */
void boss_arms_make(void *boss);                    /* 8C0BD160: makes the arms' task for a boss */
void boss_arm_make(void *boss, BossArm *arm);       /* 8C0BD188: makes an arm's four pieces */
void boss_arm_draw(void *boss, BossArm *arm);       /* 8C0BD21C: draws an arm and hits its pieces that are left */

#endif
