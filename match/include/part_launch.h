/* part_launch.h: the parts made from a stage record (match/src/part_launch.c), and the extra room they keep after
   their work (the 'extra' pointer of part.h's families) */
#ifndef PART_LAUNCH_H
#define PART_LAUNCH_H

#include "sdk.h"
#include "part.h"

/* a family C part flying off (8C0A8518): its kind, a timer, the record's two floats */
typedef struct FlyExtra {
    Uint8 kind;                     /* +0x00: the record's byte +0x39 */
    Uint8 unk_01;
    Uint16 timer;                   /* +0x02: 0 */
    Float a1c;                      /* +0x04: the record's float +0x1C */
    Float speed;                    /* +0x08: the record's float +0x18 (its speed) */
} FlyExtra;

/* a family B part falling (8C0A8628, step 8C0A8578): its kind and a timer */
typedef struct FallExtra {
    Uint8 kind;                     /* +0x00: the record's byte +0x39 */
    Uint8 unk_01;
    Uint16 timer;                   /* +0x02: 0 */
} FallExtra;

/* a family B part spinning (8C0A81EC, step 8C0A8064): its counters and its radius */
typedef struct SpinExtra {
    Uint8 kind;                     /* +0x00: 0 */
    Uint8 unk_01;
    Uint16 counter;                 /* +0x02: 0 (the step's count) */
    Uint8 unk_04[4];
    Sint32 power;                   /* +0x08: 0 (the step's, up to 0x120) */
    Uint16 angle;                   /* +0x0C: 0 (the step's turn, 0x100 a frame) */
    Uint8 unk_0e[2];
    Float r;                        /* +0x10: 0.75 (the speed the part starts at) */
    Uint8 unk_14[0xC];
    Sint32 unk_20;                  /* +0x20: 0 */
} SpinExtra;

/* the 0x3C init record a ship part is made from (part_init of body.c reads it): the place, the angles, the team
   (+0x38: 0 is team 0x35, else 0x36) and the frames (+0x39) */
typedef struct BurstRec {
    Float x;                        /* +0x00 */
    Float y;                        /* +0x04 */
    Float z;                        /* +0x08: not set by the burst (what was there stays) */
    Sint32 rot[3];                  /* +0x0C: the part's rot x (not set), y, z */
    Float unk_18;                   /* +0x18: 0 (set by ship_burst_make; the burst does not read it) */
    Float unk_1c;                   /* +0x1C: -0.5 (set by ship_burst_make) */
    Float unk_20;                   /* +0x20: 0 (set by ship_burst_make) */
    Uint8 unk_24[0x14];             /* +0x24 .. 0x37: not set by the burst */
    Uint8 team;                     /* +0x38 */
    Uint8 frames;                   /* +0x39 */
    Uint8 unk_3a[2];
} BurstRec;

/* a ship burst task (8C0A8244, list 3, work 0x4C): its side, its team flag, the count to its next pair, the pairs */
typedef struct ShipBurst {
    Uint8 side;                     /* +0x00: 0 or 1: the first part's side; flips after each pair */
    Uint8 flag;                     /* +0x01: the team of the first part; flips after two pairs */
    Uint8 unk_02[2];
    Uint16 interval;                /* +0x04: 20 frames between pairs */
    Uint16 counter;                 /* +0x06: frames since the last pair */
    Uint16 bursts;                  /* +0x08: pairs made since the count was reset */
    Uint8 unk_0a[2];
    BurstRec rec;                   /* +0x0C: the record the ship parts are made from */
    Uint8 unk_48[4];
} ShipBurst;

void ship_burst_update(void *work);
ShipBurst *ship_burst_make(void);                               /* 8C0A8390 */
PartC *part_c_flight_make(Uint8 *src);
Sint32 part_b_fall_step(void *work);
void part_b_fall_make(Uint8 *src);
PartB *part_b_spin_make(Uint8 *src);

#endif
