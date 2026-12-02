/* swarm.h: stage 1's swarms (match/src/swarm.c): spawner tasks on list 3 that, from a template of 0x40 bytes, make
   parts (FUN_8c093ed4: a task of its own with a step routine at +0x74 and its extra data at +0x78) that swing
   from side to side down the field (swarm_step, swarm_step_b) or fly straight (swarm_drift_step). */
#ifndef SWARM_H
#define SWARM_H

#include "sdk.h"

/* the template a part is made from (0x40 bytes; the spawner's work holds one) */
typedef struct SwarmSrc {
    Float pos[3];                   /* +0x00: x, y, z (the rows' spawner sets them; the swing's parts take theirs from p) */
    Sint32 unk_0c;
    Sint32 angle;                   /* +0x10: 0x8000 for a row's parts */
    Sint32 unk_14;
    Float p[3];                     /* +0x18: a swinging part's centre x, amplitude and y speed; a straight part's speed */
    Uint8 unk_24[0x14];
    Uint8 flag;                     /* +0x38: 0 or 1: the side; a row's part flag */
    Uint8 phase;                    /* +0x39: the swing's starting angle (high byte: 0x38 or 0xB8) */
    Uint8 rate;                     /* +0x3A: the swing's angle rate (high byte) */
    Uint8 unk_3b[5];
} SwarmSrc;

/* a swinging part's extra data (0x18 bytes, at its +0x78) */
typedef struct SwarmData {
    Float cx;                       /* +0x00: the centre x */
    Float amp;                      /* +0x04: the swing's width */
    Float vy;                       /* +0x08: its y speed */
    Sint32 phase;                   /* +0x0C: the swing's angle, up by rate each step */
    Sint32 rate;                    /* +0x10 */
    Sint32 phase2;                  /* +0x14: swarm_step_b's: the angle since the last restart */
} SwarmData;

/* a part (FUN_8c093ed4's work: 0x7C bytes and the extra data after them) */
typedef struct SwarmPart {
    Uint8 flag;                     /* +0x00: it ends once it is below y 0 while this is set */
    Uint8 unk_01[3];
    Float pos[3];                   /* +0x04: x, y, z */
    Float d[3];                     /* +0x10: its last step */
    Uint8 unk_1c[4];
    Sint32 angle;                   /* +0x20: from the last step's x: 0x8000 - x * 4096 */
    Uint8 unk_24[0x50];
    Sint32 (*step)(struct SwarmPart *p);   /* +0x74: its step; 1 ends the part */
    void *data;                     /* +0x78: its extra data */
} SwarmPart;

/* a spawner's work (0x48 bytes): the first row's task (swarm_spawn_update) */
typedef struct SwarmSpawn {
    Uint8 state;                    /* +0x00: 0 waits 46 frames, 1 spawns */
    Uint8 side;                     /* +0x01: which side the next parts' flag */
    Uint16 timer;                   /* +0x02 */
    Uint16 step;                    /* +0x04: 0 to 3 */
    Uint8 unk_06[2];
    SwarmSrc src;                   /* +0x08: the template (copied from DAT_8c0e1958) */
} SwarmSpawn;

/* a row spawner's work (0x4C bytes): swarm_row_update */
typedef struct SwarmRow {
    SwarmSrc src;                   /* +0x00: x +/-32, y at its start; a row's part */
    Float y;                        /* +0x40: where the row is now (it ends below -40) */
    Float dy;                       /* +0x44: its speed */
    Uint16 timer;                   /* +0x48: frames to the next part, 48 */
    Uint8 count;                    /* +0x4A: parts made, 0 to 3 (flag flips at 3) */
    Uint8 pad;
} SwarmRow;

/* the second spawner's work (0x48 bytes): swarm_rows_update */
typedef struct SwarmRows {
    Uint8 state;                    /* +0x00 */
    Uint8 side;                     /* +0x01 */
    Uint16 timer;                   /* +0x02 */
    Uint16 step;                    /* +0x04 */
    Uint8 unk_06[0x42];
} SwarmRows;

Sint32 swarm_step(SwarmPart *p);
void swarm_init(SwarmPart *p, SwarmSrc *src);
SwarmPart *swarm_make(SwarmSrc *src);
void swarm_spawn_update(void *work);
SwarmSpawn *swarm_spawn_create(void);
Sint32 swarm_step_b(SwarmPart *p);
void swarm_init_b(SwarmPart *p, SwarmSrc *src);
SwarmPart *swarm_make_b(SwarmSrc *src);
Sint32 swarm_drift_step(SwarmPart *p);
SwarmPart *swarm_make_drift(SwarmSrc *src);
void swarm_row_update(void *work);
void swarm_row_create(Float y, Float dy, Uint8 side, Sint8 n);
void swarm_rows_update(void *work);
SwarmRows *swarm_rows_create(void);

#endif
