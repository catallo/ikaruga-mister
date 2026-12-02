/* stage4_node.h: the node hook of stage 4's part model (match/src/stage4_node.c). The part's work (0x8C bytes, made by
   8C0BC660 with model 0x20005 in it) is a Part whose place is turned about Y by its angle, and whose second place (the
   far point, at +0x80) and scale (+0x88) are set by the hook. */
#ifndef STAGE4_NODE_H
#define STAGE4_NODE_H

#include "sdk.h"
#include "part.h"

typedef struct Stage4Node {
    Part p;                         /* +0x00: its place (pos), its angle about Y (rot_y), its hit object */
    Uint8 unk_68[0x18];             /* +0x68: the model and the caller's values */
    NJS_POINT2 far;                 /* +0x80: the far point's place (on the field), from the table at 8C0F6A34 */
    Float scale;                    /* +0x88: 1.0004 (0x3F800D1B) */
} Stage4Node;

void stage4_part_node(void *work);

#endif
