/* boss_side_update.h: the update of a boss side (match/src/boss_side_update.c; the side is made by boss_side_make
   in boss_side.c, a task with this update, boss_side_draw, work 0xFC, list 3). The work is the same as BossSide's,
   with the fields the update reads and writes named. */
#ifndef BOSS_SIDE_UPDATE_H
#define BOSS_SIDE_UPDATE_H

#include "sdk.h"
#include "collide.h"
#include "model.h"

typedef struct SideWork {
    Uint8 phase;                    /* +0x00: the move: 0 start, 1 rise, 2 drop, 3 wait, 4 turn, 5 nothing */
    Uint8 flip;                     /* +0x01: rand16 & 1 at the start of a wait */
    Uint8 unk_02;                   /* +0x02: 0 at the start of a wait */
    Uint8 step;                     /* +0x03: the moves done, up to 0x10 (the last) */
    Uint8 level;                    /* +0x04: 4 when made: the shots' tables' row (0.1 less speed each) */
    Uint8 ending;                   /* +0x05: 1 when the fight is over: the update ends the task */
    Uint8 tick;                     /* +0x06: 0 to 0x4F: the wide shot at 0 */
    Uint8 rounds;                   /* +0x07: counted at each wide shot */
    Uint8 state;                    /* +0x08: 0 fight, 1 waits 0x3C frames for the burst, 2 over */
    Uint8 delay;                    /* +0x09: frames in state 1 */
    Uint8 dead_a;                   /* +0x0A: the first hit object destroyed */
    Uint8 dead_b;                   /* +0x0B: the second hit object destroyed */
    Uint8 landed;                   /* +0x0C: set by whoever hit it, cleared by the rise */
    Uint8 unk_0d;
    Uint16 time;                    /* +0x0E: frames of the start's rise, of a wait */
    Uint8 sub;                      /* +0x10: the swing: 0 none, 1 rises, 2 hangs */
    Uint8 glow;                     /* +0x11: 1 while the swing hangs (and the first part not done) */
    Uint8 unk_12[2];
    Sint32 swing;                   /* +0x14: the swing's angle */
    Sint32 spin;                    /* +0x18: the turn the model takes (spin_rate added) */
    Sint32 spin_rate;               /* +0x1C */
    Float lift;                     /* +0x20 */
    Sint32 spin_to;                 /* +0x24: where spin_rate goes */
    Sint32 turn_rate;               /* +0x28: the aim's turn, up to 0xC0 either way */
    Float fall;                     /* +0x2C: the drop's speed */
    Uint16 wait;                    /* +0x30: frames to wait before the shots */
    Uint8 shot_n;                   /* +0x32: frames since the last shot */
    Uint8 shot_k;                   /* +0x33: the shot number, 0 to 5 */
    Sint32 curve;                   /* +0x34: angle for the moves (njCos) */
    Float from;                     /* +0x38 */
    Float to;                       /* +0x3C */
    NJS_POINT3 pos;                 /* +0x40 */
    Float vel[3];                   /* +0x4C: the start's velocity */
    Uint8 unk_58;                   /* +0x58: the motion's flags */
    Uint8 motion_done;              /* +0x59: motion_step's answer */
    Uint8 motion;                   /* +0x5A */
    Uint8 unk_5b;
    Float frame;                    /* +0x5C */
    NJS_POINT3 gun;                 /* +0x60: the point the shots come from */
    Sint32 rot_x;                   /* +0x6C */
    Sint32 aim;                     /* +0x70 */
    Sint32 unk_74;
    ModelNode *nodes;               /* +0x78 */
    HitObj hit_a;                   /* +0x7C */
    HitObj hit_b;                   /* +0xBC */
} SideWork;

void boss_side_update(void *work);      /* 8C0AC834 */

#endif
