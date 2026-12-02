/* obj_draw.c: the draws of a model with an object's flags. obj_flags gives the flags of an object that is lit: a
   point light at its place (turned by calc_point_rot, and lifted and pushed back by its scale), its size 8 and 16
   times the scale; the four draws take those flags and call the model's draw with them */
#include "sdk.h"
#include "ikmath.h"
#include "light.h"
#include "model.h"
#include "obj_draw.h"

extern Float DAT_8c0e0800[3];                       /* 8C0E0800: the light's colour */

/* 8C090040: the flags an object's draw takes: 0x10000 when bit 0 of +0x02 is clear, and 0x4000 when the object is
   lit (+0x00 bits 1 and 2 clear, the nibble of +0x03 not 0): then the light is set at its place */
Uint32 obj_flags(Uint32 flags, DrawObj *o)
{
    NJS_POINT3 p;
    Float s;

    if ((o->unk_02 & 1) == 0) {
        flags = flags | 0x10000;
    }
    if ((o->flags & 6) == 0 && (o->unk_03 & 0xF) != 0) {
        s = o->scale;
        calc_point_rot(&o->place, &p);
        p.y = p.y - s * 4.0f;
        p.z = p.z + s * 4.0f;
        light_point(((flags & 3) >> 1) + 1, &p, DAT_8c0e0800, s * 8.0f, s * 16.0f);
        flags = flags | 0x4000;
    }
    return flags;
}

/* 8C0900F4: a model's draw with the object's flags */
Sint32 obj_model_draw(Uint32 flags, Uint32 id, DrawObj *o)
{
    return model_draw(obj_flags(flags, o), id);
}

/* 8C090118: a model's motion draw at a frame, with the object's flags */
Sint32 obj_model_draw_motion(Float frame, Uint32 flags, Uint32 id, DrawObj *o, Sint32 motion)
{
    return model_draw_motion(frame, obj_flags(flags, o), id, motion);
}

/* 8C09014C: a model's draw by its nodes, with the object's flags */
Sint32 obj_model_draw_nodes(Uint32 flags, Uint32 id, DrawObj *o, ModelNode *nodes, void *arg)
{
    return model_draw_nodes(obj_flags(flags, o), id, nodes, arg);
}

/* 8C090178: a model's draw by its nodes at a motion's frame, with the object's flags */
Sint32 obj_model_draw_nodes_motion(Float frame, Uint32 flags, Uint32 id, DrawObj *o, ModelNode *nodes,
                                   void *arg, Sint32 motion)
{
    return model_draw_nodes_motion(frame, obj_flags(flags, o), id, nodes, arg, motion);
}
