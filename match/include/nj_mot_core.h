/* nj_mot_core.h: Ninja's motion core (match/src/nj_mot_core.c): the walk through a motion's nodes and its keys. What the
   motion routines of nj_mot_*.c share. */
#ifndef NJ_MOT_CORE_H
#define NJ_MOT_CORE_H

#include "sdk.h"

/* the interpolation routines a motion's type picks: its keys, how many, the frame and where the value goes */
typedef void (*NjMotionIntFn)(const void *keys, Uint32 count, Float frame, void *out);
/* a getter the motion's type picks: reads the next factor of the node into out; 1 when the motion has it, else 0 */
typedef Sint32 (*NjMotionGetFn)(void *out);

typedef struct NjMotionInfo {       /* 0x48 bytes: a motion being walked (two slots, 8C11F038) */
    Uint8 *node;                    /* +0x00: the current node's NJS_MDATA (factor pointers, then their counts) */
    Uint32 nb_off;                  /* +0x04: where the counts begin in a node (4 bytes a factor) */
    Uint32 stride;                  /* +0x08: a node's size (8 bytes a factor) */
    void **p;                       /* +0x0c: the node's key arrays */
    Uint32 *nb;                     /* +0x10: the node's key counts */
    Float frame;                    /* +0x14 */
    Uint32 nbFrame;                 /* +0x18 */
    Uint32 factor;                  /* +0x1c: the factor the next getter reads */
    Uint32 type;                    /* +0x20: the motion's NJD_MTYPE bits */
    NjMotionIntFn int_f3;           /* +0x24: the interpolation of three floats (position, scale) */
    NjMotionIntFn int_a3;           /* +0x28: of three angles */
    NjMotionIntFn int_a1;           /* +0x2c: of one angle */
    NjMotionIntFn int_sa3;          /* +0x30: of three short angles */
    NjMotionGetFn get_pos;          /* +0x34 */
    NjMotionGetFn get_ang;          /* +0x38: three angles */
    NjMotionGetFn get_scl;          /* +0x3c */
    NjMotionGetFn get_quat;         /* +0x40 */
    NjMotionGetFn get_sang;         /* +0x44: three short angles */
} NjMotionInfo;

extern NjMotionInfo nj_motion_info[2];  /* 8C11F038 */
extern NjMotionInfo *nj_motion_cur;     /* 8C11F0C8: the slot in use */
extern NJS_MOTION mwg_rnv_dfno;         /* 8C0D7860: the motion njStartMotionEx takes for a null one (named so by the SDK's listing of another library) */

void njSetNextMotionNodeEx(void);                                       /* 8C058D78 */
void njStartMotionEx(const NJS_MOTION *motion, Float frame);            /* 8C058D9C */
void njSetCurMotionInfoPtr(NjMotionInfo *info);                         /* 8C058E22 */
void njSetCurMotionInfoSlot(int slot);                               /* 8C058E28 */
Uint32 njMotionSearchKey(const void *keys, Uint32 stride, Uint32 count, Uint32 key);      /* 8C058E3E (Sega's _njMotionSearchKey) */
void njGetMotionLinearKeys(Float frame, const void *keys, Uint32 stride, Uint32 count, const Uint32 **k0, const Uint32 **k1, Float *t);   /* 8C058E70 */
Uint32 njMotionSearchKey16(const void *keys, Uint32 stride, Uint32 count, Uint16 key);   /* 8C058F4E */
void njGetMotionLinearKeys16(Float frame, const void *keys, Uint32 stride, Uint32 count, const Uint16 **k0, const Uint16 **k1, Float *t);   /* 8C058F84 */

#endif
