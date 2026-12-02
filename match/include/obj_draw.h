/* obj_draw.h: the draws of a model with an object's flags (match/src/obj_draw.c). The object's first words give
   the flags: a point light for an object that is lit (obj_flags), then model_draw, model_draw_motion,
   model_draw_nodes and model_draw_nodes_motion take the object's flags with their own arguments. */
#ifndef OBJ_DRAW_H
#define OBJ_DRAW_H

#include "sdk.h"
#include "model.h"

/* the object a draw takes its flags from (the first 0x38 bytes it reads) */
typedef struct DrawObj {
    Uint16 flags;                   /* +0x00: bits 1 and 2 clear, and the low nibble of +0x03, make it lit */
    Uint8 unk_02;                   /* +0x02: bit 0 clear: the 0x10000 flag (model_draw's: not a shadow) */
    Uint8 unk_03;                   /* +0x03: low nibble: lit when not 0 */
    Uint8 unk_04[0x28];             /* +0x04 to +0x2B */
    NJS_POINT3 place;               /* +0x2C: the place the light is at (turned by calc_point_rot) */
    Float scale;                    /* +0x38: the scale: the light's near is 8 times it, its far 16 times */
} DrawObj;

Uint32 obj_flags(Uint32 flags, DrawObj *o);
Sint32 obj_model_draw(Uint32 flags, Uint32 id, DrawObj *o);
Sint32 obj_model_draw_motion(Float frame, Uint32 flags, Uint32 id, DrawObj *o, Sint32 motion);
Sint32 obj_model_draw_nodes(Uint32 flags, Uint32 id, DrawObj *o, ModelNode *nodes, void *arg);
Sint32 obj_model_draw_nodes_motion(Float frame, Uint32 flags, Uint32 id, DrawObj *o, ModelNode *nodes,
                                   void *arg, Sint32 motion);

#endif
