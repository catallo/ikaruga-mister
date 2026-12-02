/* nj_shape.h: Ninja's compact shapes (match/src/nj_shape.c): a chunk model's vertices moved between key shapes */
#ifndef NJ_SHAPE_H
#define NJ_SHAPE_H

#include "sdk.h"

typedef struct NjShapeKeys {        /* 8 bytes: one vertex chunk of a node in a shape motion */
    const Uint32 *keys;             /* +0: its keys, a frame and a shape's number each */
    Uint16 nb;                      /* +4: how many */
    Uint16 index;                   /* +6: which of a shape's chunk vertex lists is this chunk's */
} NjShapeKeys;

typedef struct NjShapeNode {        /* 8 bytes: a node of a shape motion (an NJS_MDATA1) */
    NjShapeKeys *p;                 /* +0: its vertex chunks' keys, or none */
    Uint32 nb;                      /* +4: how many vertex chunks */
} NjShapeNode;

typedef struct NjShapeInfo {        /* 0x1c bytes: a shape motion being walked (two slots, 8C11F0DC) */
    NjShapeNode *node;              /* +0x00: the current node */
    Float frame;                    /* +0x04 */
    Uint32 nbFrame;                 /* +0x08 */
    Uint32 nb;                      /* +0x0c: the node's vertex chunks */
    NjShapeKeys *keys;              /* +0x10: the next vertex chunk's keys */
    Uint32 stamp;                   /* +0x14: counts the shape motions started: which one a group's keys were found for */
    Uint32 group;                   /* +0x18: the current vertex chunk's key group */
} NjShapeInfo;

typedef struct NjShapeGroup {       /* 16 bytes: a key group's place between two shapes (the shape buffer's entries) */
    Uint32 stamp;                   /* +0: the shape motion it was found for */
    Uint32 a;                       /* +4: the shape before the frame */
    Uint32 b;                       /* +8: the shape after it */
    Float rate;                     /* +0xc: how far from a to b */
} NjShapeGroup;

extern NjShapeInfo nj_shape_info[2];    /* 8C11F0DC */
extern NjShapeInfo *nj_shape_cur;       /* 8C11F114: the slot in use */
extern void *nj_shape_buf;              /* 8C11F118 (nj_misc2.c): the key groups' places */
extern const NJS_CSHAPELIST *nj_shape_list;     /* 8C11F11C (nj_misc2.c) */

void njSetNextShapeNodeEx(void);                                        /* 8C05AE4C */
void njStartShapeEx(const NJS_MOTION *shape, Float frame);              /* 8C05AE6C */
void njSetCurShapeInfoPtr(NjShapeInfo *info);                           /* 8C05AE9E */
void njSetCurShapeInfoSlot(int slot);                                   /* 8C05AEA4 */
void njCalcShapeVlist(const NJS_CNK_MODEL *cnkmodel);                   /* 8C05AED8 */
void njGetShapeGroupID(void);                                           /* 8C05AF28 */
void njCnkPushPopShape(NJS_CNK_OBJECT *obj);                            /* 8C05B034 (Sega's _njCnkPushPopShape) */
void njSetShapeVlist(Uint32 *vlist, Uint32 vtype);                      /* 8C05B1B8 */
void njSetShapeVlistSub(Float *dst, const Float *a, const Float *b, Uint32 n, Float rate);     /* 8C05B2EA (Sega's _njSetShapeVlistSub) */

#endif
