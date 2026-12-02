/* boss_ring.h: the big boss's ring of shooters (match/src/boss_ring.c). A ring is a task on list 1 (no draw) made for the big
   boss: it sits on a circle of radius 42.5 about the boss's centre (DAT_8c200e08) at its angle, fires shots (boss_shot.h)
   with a follow while the boss's flag +0x47 is set, and its box is turned by its heading and probed while it lives. */
#ifndef BOSS_RING_H
#define BOSS_RING_H

#include "sdk.h"
#include "area.h"
#include "big_boss.h"

/* a ring's work: 0x5C bytes, its task header before it */
typedef struct BossRing {
    BigBoss *boss;                  /* +0x00: the big boss it is for (its flag +0x3F0 ends it, its flag +0x47 lets it fire) */
    Uint8 flags;                    /* +0x04: bit 0 swaps the side its shots and follow take; bit 7 picks the table of points */
    Uint8 pad_05;
    Uint16 timer;                   /* +0x06: frames while the boss fires (counted only while its flag +0x47 is set) */
    Uint16 count;                   /* +0x08: the shots it has fired */
    Sint32 offset;                  /* +0x0C: its angle on the circle, added to the core's angle */
    Sint32 heading;                 /* +0x10: 0x8000 less its angle: the heading of its shots */
    NJS_POINT3 pos;                 /* +0x14: its place on the circle (boss_ring_place) */
    Float *table;                   /* +0x20: its shape's four points (8 floats): DAT_8c0f6ba4 or DAT_8c0f6bc4 */
    Float pts[8];                   /* +0x24: a copy of the table: the points of its box */
    Area box;                       /* +0x44: its box, turned by its heading and added to the probe list */
} BossRing;

void boss_ring_place(BossRing *r);                                          /* 8C0BE3AC */
void boss_ring_update(void *work);                                          /* 8C0BE418 */
void boss_ring_make(BigBoss *boss, Sint32 offset, Uint8 flags);            /* 8C0BE554 */

#endif
