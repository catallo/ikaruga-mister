/* side_ctl.h: the side controller, a task of two sides (the two ships' colours): its make (side_ctl_make, 8C0D0204), its
   place on the stage (side_ctl_place, 8C0CF790) and its fire (side_ctl_fire, 8C0CF868). The task is on list 2, work 0x290,
   made with the update side_ctl_update and the draw FUN_8c0cf5ac (not named here). */
#ifndef SIDE_CTL_H
#define SIDE_CTL_H

#include "sdk.h"

typedef struct SideCtl {
    Uint8 state;                    /* +0x00: the update's switch */
    Sint8 side[2];                  /* +0x01: each side's colour (0 or 1); -1 when the side is off */
    Uint8 unk_03;
    Uint8 unk_04;                   /* +0x04: 0xFF at make */
    Uint8 unk_05;
    Sint16 frame;                   /* +0x06: the update's frame count */
    Float pos[2][3];                /* +0x08: each side's place on the stage's path (x, y, z): side_ctl_place takes x and y */
    Uint8 unk_20[0x138 - 0x20];
    Uint32 unk_138;                 /* +0x138: 0 at make */
    Uint32 unk_13c;                 /* +0x13C: 0 at make */
    Uint8 unk_140[0x152 - 0x140];
    Uint8 unk_152;                  /* +0x152: 0 at make */
    Uint8 unk_153;                  /* +0x153: 0 at make */
    Uint8 fire[2];                  /* +0x154: each side's flag: set by side_ctl_fire when the side's frame is one past its fire */
    Float unk_158;                  /* +0x158: 0.5 at make */
    Uint8 unk_15c[0x164 - 0x15C];
    Uint32 unk_164;                 /* +0x164: 0 at make */
    Sint32 angle[4];                /* +0x168: four rand16 at make (the sides' angles) */
    Uint8 unk_178[0x278 - 0x178];
    Float point[2][3];              /* +0x278: each side's point in the view (side_ctl_place: njCalcPointEx) */
} SideCtl;

void side_ctl_make(void);                       /* 8C0D0204 */
void side_ctl_place(SideCtl *w, Uint32 side);   /* 8C0CF790 */
void side_ctl_fire(SideCtl *w, Uint32 side);    /* 8C0CF868 */

#endif
