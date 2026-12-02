/* fork.h: the forks (match/src/fork.c): two arms on a control task (fork_ctl_make, work 0x88, list 3) send a fork out
   each cycle; a fork is a family B part (part.h) whose dying routine (fork_split) makes two forks of its own while its
   generation is under 2. The control counts the live forks (the forks' link at +8 points at it). */
#ifndef FORK_H
#define FORK_H

#include "sdk.h"
#include "part.h"

/* a fork's spec: the 0x3C record part_make takes (its place, its angles, the team byte at +0x38), with its velocity
   (+0x18, +0x1C) and its generation (+0x39) */
typedef struct ForkSpec {
    Float pos[3];                   /* +0x00: the place (x, y, z) */
    Angle rot[3];                   /* +0x0C: the angles about X, Y, Z */
    Float vel_x;                    /* +0x18: the velocity (the part's vel.x) */
    Float vel_y;                    /* +0x1C: the velocity (vel.y) */
    Uint8 pad_20[0x18];
    Uint8 team;                     /* +0x38: 0 for side 0x35, 1 for 0x36 (part_init) */
    Uint8 gen;                      /* +0x39: the fork's generation (copied to its link) */
    Uint8 pad_3a[2];
} ForkSpec;

/* a fork's link: the 12 bytes after its work (PartB's extra) */
typedef struct ForkLink {
    Uint16 unk_00;
    Uint8 unk_02;
    Uint8 unk_03;
    Uint8 gen;                      /* +0x04: the fork's generation: 2 and over do not split */
    Uint8 pad_05[3];
    struct ForkCtl *parent;         /* +0x08: the control task, whose count of forks this fork is in */
} ForkLink;

/* the control task's work: 0x88 bytes after its header. Each cycle is a timer of 24 frames; each cycle sends a fork
   from one arm, then moves that arm along x. */
typedef struct ForkCtl {
    Uint16 timer;                   /* +0x00: frames to the next cycle (24 when set) */
    Uint16 count;                   /* +0x02: the live forks (counted by fork_make and fork_split) */
    Uint8 unk_04;                   /* +0x04: 0 when made */
    Uint8 on;                       /* +0x05: 1 when made */
    Uint8 cycle;                    /* +0x06: the cycle (up to 24): odd cycles send from the right arm, even from the left */
    Uint8 pad_07;
    ForkSpec left;                  /* +0x08: the left arm: its x runs from -18.75 by 7.5 (wraps to 18.75 past 18.75) */
    Uint8 pad_44[4];
    ForkSpec right;                 /* +0x48: the right arm: its x runs from 18.75 down by 7.5 (wraps to -18.75) */
    Uint8 pad_84[4];
} ForkCtl;

/* a fork: a family B part (part_b_make, extra 0xC) with fork_split as its dying routine */
typedef struct Fork {
    PartB part;
} Fork;

void fork_split(void *work);                        /* 8C0B37FC */
void fork_make(ForkSpec *src, ForkCtl *parent);     /* 8C0B3904 */
void fork_ctl_update(void *work);                   /* 8C0B398C */
void fork_ctl_make(void);                           /* 8C0B3A78 */

#endif
