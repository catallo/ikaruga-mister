/* satellite_fx.h: a satellite that is made by a boss part's parent and fires homing shots while the parent fires
   (match/src/satellite_fx.c). Its work (0x80) is a satellite (satellite.h: place at +0x04, parent at +0x7C, motion at
   +0x69), its stage event at +0x28 (stage_bar_set; start at +0x30) and its hit object at +0x28 (obj_make). */
#ifndef SATELLITE_FX_H
#define SATELLITE_FX_H

#include "sdk.h"
#include "satellite.h"

typedef struct SatFx {
    Uint8 unk_00;                   /* +0x00: 0 (a byte) */
    Uint8 unk_01[3];
    NJS_POINT3 pos;                 /* +0x04: its place */
    NJS_POINT3 vel;                 /* +0x10: its move since last frame (old place less new) */
    Uint8 unk_1C[0x0C];
    Uint8 ev_hit[0x40];             /* +0x28: the hit object (obj_make), also the stage event (start +0x30) */
    Uint8 unk_68;                   /* +0x68 */
    Uint8 motion;                   /* +0x69 */
    Uint8 unk_6A;                   /* +0x6A: 1 once the parent's wave has started */
    Uint8 unk_6B;
    Uint16 count;                   /* +0x6C: the frames (a homing shot every four) */
    Uint8 unk_6E[0x2];
    void *homer_a;                  /* +0x70: the last homing shot of kind A (0 when none) */
    void *homer_b;                  /* +0x74: the last homing shot of kind B */
    Uint32 team_flags;              /* +0x78: 0x30001 (team 0x35) or 0x30002 (team 0x36) */
    SatParent *parent;              /* +0x7C */
} SatFx;

void satellite_update(void *work);                              /* 8C0AD954 */
void satellite_make(void *parent, Uint8 motion, Uint8 side);    /* 8C0ADBF8 */

#endif
