/* boss2_main.h: the second boss (match/src/boss2_main.c): its update (task 8C0A3190 / draw 8C0A2064, work 0x7A8,
   list 3, made by 8C0A49AC): a state machine of 26 states, and the opening move it runs first. */
#ifndef BOSS2_MAIN_H
#define BOSS2_MAIN_H

#include "sdk.h"

/* the second boss's two parts: model objects whose +0x4C / +0x60 point at a small record (+4: a flag zeroed when
   the part is first hit) and whose +0x40 / +0x54 hold a routine */
typedef struct Boss2Obj {
    Uint8 unk_00[0x40];
    void *hit_a;                    /* +0x40: set when the first part is hit (8C0A1E98) */
    Uint8 unk_44[8];
    struct { Sint32 unk_0, hide; } *rec_a;     /* +0x4C */
    Uint8 unk_50[4];
    void *hit_b;                    /* +0x54: the second part's (8C0A1EAC) */
    Uint8 unk_58[8];
    struct { Sint32 unk_0, hide; } *rec_b;     /* +0x60 */
    Uint8 unk_64[0x1C];
} Boss2Obj;

/* a stage event's slot (stage_bar_set): 0x40 bytes of which these are known */
typedef struct Boss2Ev {
    Uint8 unk_00[2];
    Uint8 side;                     /* +0x02: bit 0 picks the shot's sprite kind (0x11 or 0x22) */
    Uint8 unk_03[5];
    Uint16 start;                   /* +0x08: the first place of the section: 0 when it has started */
    Uint8 unk_0a[0x36];
} Boss2Ev;

/* a side's block of 0x120 bytes (two of them, at +0x568) */
typedef struct Boss2Side {
    Float pos[3];                   /* +0x00: the part's place (a piece starts here) */
    Float gun[3];                   /* +0x0C: where its shots start */
    Uint8 unk_18[0x18];
    Float snd[3];                   /* +0x30: where its sounds are */
    Uint8 unk_3c[0x120 - 0x3C];
} Boss2Side;

/* the second boss's work, 0x7A8 bytes after the task header */
typedef struct Boss2 {
    Uint8 hit_a;                    /* +0x00: 1 when the first part was hit */
    Uint8 hit_b;                    /* +0x01 */
    Uint8 unk_02[2];
    Uint8 done_a;                   /* +0x04: the first part is finished */
    Uint8 done_b;                   /* +0x05 */
    Uint8 state;                    /* +0x06 */
    Uint8 next;                     /* +0x07: the state to go to when a wait (state 4) ends */
    Uint8 motion;                   /* +0x08: the main motion's number (motion_step's n: 0, 1, 2) */
    Sint8 mflags;                   /* +0x09: motion_step's flags for it (1 loops, 2 backwards) */
    Uint8 mend;                     /* +0x0A: 1 when that motion has reached its end */
    Uint8 mend_ab;                  /* +0x0B: the two parts' motions (+0x148, +0x14C) ended */
    Uint8 mend_cd;                  /* +0x0C: the two parts' motions (+0x150, +0x154) ended */
    Uint8 round;                    /* +0x0D: how many times state 0x13 has finished */
    Uint8 closing;                  /* +0x0E: 1 when the ships are held to leave */
    Uint8 hurt;                     /* +0x0F: 0 to 4: how much (the stage's flag bit 4 each frame) */
    Sint8 port;                     /* +0x10: the sound port of the one-shot sound (-1 none) */
    Uint8 unk_11;
    Sint16 sound;                   /* +0x12: that sound's id */
    Uint8 part_c;                   /* +0x14: the third part's motion is played by 8C0A2A14 */
    Uint8 part_d;                   /* +0x15 */
    Uint8 unk_16[0x94 - 0x16];
    Uint8 part_e;                   /* +0x94 */
    Uint8 part_f;                   /* +0x95 */
    Uint8 unk_96[0x114 - 0x96];
    Uint8 timer_on;                 /* +0x114: set to start the boss's timer (boss_timer_create's start) */
    Uint8 timer_end;                /* +0x115: the timer's end flag */
    Uint8 shots;                    /* +0x116: shots fired: bit 0 the side, bit 1 aimed with no spread */
    Uint8 unk_117;
    Sint16 shot_wait;               /* +0x118 */
    Uint16 timer;                   /* +0x11A: the state's frame count */
    Uint16 limit;                   /* +0x11C: the wait's length (state 5) */
    Uint8 unk_11e[2];
    Float pos[3];                   /* +0x120 */
    Sint32 unk_12c;                 /* +0x12C: down 8 a frame while it breaks up (state 0x18) */
    Uint8 unk_130[4];
    Sint32 unk_134;                 /* +0x134: up 16 a frame while it breaks up; the opening's tilt */
    Uint8 unk_138[4];
    Float drift;                    /* +0x13C */
    Uint8 unk_140[4];
    Float frame_a;                  /* +0x144: the main motion's frame */
    Float frame_b;                  /* +0x148 */
    Float frame_c;                  /* +0x14C */
    Float frame_d;                  /* +0x150 */
    Float frame_e;                  /* +0x154 */
    Float step_a;                   /* +0x158 */
    Float step_b;                   /* +0x15C */
    Float step_c;                   /* +0x160 */
    Uint8 unk_164[8];
    Float level;                    /* +0x16C */
    Float level_to;                 /* +0x170 */
    Sint32 wave;                    /* +0x174 */
    Sint32 swing;                   /* +0x178 */
    Sint32 ang_a;                   /* +0x17C */
    Sint32 ang_b;                   /* +0x180 */
    Uint8 debris_n[2];              /* +0x184: each side's next trail point for ship_debris_emit (0 to 5) */
    Uint8 open_state;               /* +0x186: the opening move's state */
    Uint8 unk_187;
    Sint32 open_t;                  /* +0x188 */
    Sint32 open_t2;                 /* +0x18C */
    Uint8 unk_190[4];
    Uint8 unk_194[0x40];
    Boss2Ev ev_a;                   /* +0x1D4 */
    Boss2Ev ev_b;                   /* +0x214 */
    Uint8 unk_254[0x100];
    Boss2Obj *obj[5];               /* +0x354 */
    Float matrix[16];               /* +0x368 */
    Uint8 unk_3a8[0x568 - 0x3A8];
    Boss2Side side[2];              /* +0x568 */
} Boss2;

Sint32 boss2_open(Boss2 *w);
void boss2_update(void *work);

#endif
