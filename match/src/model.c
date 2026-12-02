/* model.c: the models of the banks: scrolling a model's texture, the drawing state, drawing a model whole,
   part by part (a tree of nodes, each with its own routines) and in a motion */
#include "sdk.h"
#include <NjCnkEasy.h>
#include <NjCnkEasyM.h>
#include <NjCnkSimple.h>
#include <NjCnkSimpleM.h>
#include <NjMotion.h>
#include "fog.h"
#include "light.h"
#include "model.h"

Sint32 njCnkModelClip(NJS_CNK_MODEL *model);
/* Ninja's routines that have no name in names_sdk.tsv yet */
void njCnkSimpleDrawObject(NJS_CNK_OBJECT *object);  /* 8C042D30 */

NJS_ARGB draw_material_a = { 1.0f, 1.0f, 1.0f, 1.0f };
NJS_ARGB draw_material_b = { 1.0f, 1.0f, 1.0f, 1.0f };

void (*model_draw_object[4])(NJS_CNK_OBJECT *) = {
    njCnkEasyDrawObject, njCnkEasyMultiDrawObject, njCnkSimpleDrawObject, njCnkSimpleMultiDrawObject,
};
Sint32 (*model_draw_model[4])(NJS_CNK_MODEL *) = {
    njCnkEasyDrawModel, njCnkEasyMultiDrawModel, njCnkSimpleDrawModel, njCnkSimpleMultiDrawModel,
};
/* the motion draws (nj_3d_motion.c) are declared with the SDK's motion link type; the table takes the motion (the model's
   motions[] entry), which the link's first word is: the cast only changes the pointer's type */
#define MOTION_DRAW(F) ((void (*)(const NJS_CNK_OBJECT *, const NJS_MOTION *, Float))(F))
void (*model_draw_motion_fn[4])(const NJS_CNK_OBJECT *, const NJS_MOTION *, Float) = {
    MOTION_DRAW(njCnkEasyDrawMotionLink), MOTION_DRAW(njCnkEasyMultiDrawMotionLink),
    MOTION_DRAW(njCnkSimpleDrawMotionLink), MOTION_DRAW(njCnkSimpleMultiDrawMotionLink),
};

/* 8C07A8B0: finds the first strip chunk with UVs (type 0x41) in a model's polygon list (allocated; 0 if none) */
CnkStrips *cnk_strips_open(NJS_CNK_OBJECT *obj)
{
    Sint16 *p = obj->model->plist;
    Sint16 head, type, n;
    CnkStrips *s;

    while ((head = *p++) != 0xFF) {
        type = head & 0xFF;
        if (type < 16) {
            p++;
        } else if (type == 0x41) {
            n = p[1] & 0x3FFF;
            s = syMalloc(sizeof(CnkStrips));
            if (s == 0) return 0;
            s->n = n;
            s->strips = p + 2;
            return s;
        } else {
            p += (Uint16)*p++;
        }
    }
    return 0;
}

/* 8C07A914: adds to the u and v of every corner of the strips: scrolls the texture */
void cnk_strips_scroll(CnkStrips *s, Sint16 du, Sint16 dv)
{
    Sint16 *p = s->strips;
    Uint16 i, j;
    Sint16 len;

    for (i = 0; i < s->n; i++) {
        len = *p;
        if (len & 0x8000) len = ~len + 1; else len &= 0x7FFF;
        p++;
        for (j = 0; j < len; j++, p += 3) {
            p[1] += du;
            p[2] += dv;
        }
    }
}

/* 8C07A978 */
void cnk_strips_close(CnkStrips *s)
{
    syFree(s);
}

/* 8C07A984: the fog (or the fade, as fog_mode says) on or off as the flags ask, if the scene has one */
void draw_fog(Uint32 flags)
{
    if (fog_on != 0) {
        switch (fog_mode) {
        case 0:
            if (flags & DRAW_FOG) njFogEnable(); else njFogDisable();
            break;
        case 1:
            if (flags & DRAW_FOG) njFadeEnable(); else njFadeDisable();
            break;
        }
    }
}

/* 8C07A9FC: sets Ninja up to draw a model as the flags say; 0x3F if the model is off the screen */
Sint32 model_begin(Uint32 flags, NJS_TEXLIST *tex, NJS_CNK_OBJECT *obj)
{
    Uint32 ctl = 0;

    if (!(flags & DRAW_NOCLIP)) {
        if ((flags & DRAW_CLIP_MODEL) && njCnkModelClip(obj->model) != 0) return 0x3F;
        ctl |= 0x100;
    }
    njSetTexture(tex);
    draw_fog(flags);
    if (!(flags & 0x4000)) light_point_off(((flags & 3) >> 1) + 1);
    if (flags & 0x8000) ctl |= 0x40;
    if (((flags >> 24) & 3) == 0x03000000) ctl |= 0x8000;      /* as the game has it: never true */
    if (flags & DRAW_COLOR) {
        ctl |= 0x10;
        if (flags & DRAW_COLOR_A) {
            ctl |= 0x800;
            njSetConstantAttr(0xFFFFFFFF, NJD_FST_UA);
        }
        if (flags & DRAW_COLOR_B) njSetConstantMaterial(&draw_material_b);
        else njSetConstantMaterial(&draw_material_a);
    }
    njControl3D(ctl);
    return 0;
}

/* 8C07AB1C: draws a model of a bank (id: the bank << 16 | the model) at the current matrix */
Sint32 model_draw(Uint32 flags, Uint32 id)
{
    NJS_CNK_OBJECT *obj = banks[id >> 16].models[id & 0xFFFF].object;
    Sint32 r;

    r = model_begin(flags, banks[id >> 16].models[id & 0xFFFF].tex[(flags >> 16) & 1], obj);
    if (r != 0) return r;
    model_draw_object[flags & 15](obj);
    return 0;
}

/* 8C07AB84: counts the objects of a model's tree into model_node_count */
void model_nodes_count(NJS_CNK_OBJECT *obj)
{
    do {
        model_node_count++;
        if (obj->child != 0) model_nodes_count(obj->child);
        obj = obj->sibling;
    } while (obj != 0);
}

/* 8C07ABB4: fills the nodes for a model's tree, from model_node_index on */
void model_nodes_build(ModelNode *nodes, NJS_CNK_OBJECT *obj)
{
    Uint8 i;

    do {
        model_node_index++;
        i = model_node_index - 1;
        nodes[i].draw = 0;
        nodes[i].before = 0;
        nodes[i].object = obj;
        if (obj->child != 0) {
            nodes[i].child = &nodes[model_node_index];
            model_nodes_build(nodes, obj->child);
        } else {
            nodes[i].child = 0;
        }
        if (obj->sibling != 0) nodes[i].sibling = &nodes[model_node_index];
        else nodes[i].sibling = 0;
        obj = obj->sibling;
    } while (obj != 0);
}

/* 8C07AC60: a node for every object of a model (allocated; 0 without memory), to give to model_draw_nodes */
ModelNode *model_nodes_open(Uint32 id)
{
    NJS_CNK_OBJECT *obj = banks[id >> 16].models[id & 0xFFFF].object;
    ModelNode *nodes;

    model_node_count = 0;
    model_nodes_count(obj);
    nodes = syMalloc(model_node_count * sizeof(ModelNode));
    if (nodes != 0) {
        model_node_index = 0;
        model_nodes_build(nodes, obj);
    }
    return nodes;
}

/* 8C07ACD8 */
void model_nodes_close(ModelNode *nodes)
{
    syFree(nodes);
}

/* 8C07ACE4: draws the nodes, each at its object's place under its parent's */
void model_nodes_walk(ModelNode *n, Sint32 (*draw)(NJS_CNK_MODEL *), void *arg)
{
    do {
        njPushMatrixEx();
        njTranslateEx((NJS_VECTOR *)n->object->pos);
        njRotateEx(n->object->ang, 1);
        njScaleEx((NJS_VECTOR *)n->object->scl);
        if (n->before != 0) n->before(arg);
        if (n->object->model != 0 && !(n->object->evalflags & 8)) {
            if (n->draw != 0) n->draw(n->object->model);
            else draw(n->object->model);
        }
        if (n->child != 0) model_nodes_walk(n->child, draw, arg);
        njPopMatrixEx();
        n = n->sibling;
    } while (n != 0);
}

/* 8C07AD7C: draws a model part by part through its nodes; arg goes to the nodes' own routines */
Sint32 model_draw_nodes(Uint32 flags, Uint32 id, ModelNode *nodes, void *arg)
{
    Sint32 r;

    r = model_begin(flags, banks[id >> 16].models[id & 0xFFFF].tex[(flags >> 16) & 1],
                    banks[id >> 16].models[id & 0xFFFF].object);
    if (r != 0) return r;
    model_nodes_walk(nodes, model_draw_model[flags & 15], arg);
    return 0;
}

/* 8C07ADF4: draws the nodes, each where the motion that was started puts it */
void model_nodes_walk_motion(ModelNode *n, Sint32 (*draw)(NJS_CNK_MODEL *), void *arg)
{
    do {
        njPushMatrixEx();
        njMotionTransformEx(n->object);
        if (n->before != 0) n->before(arg);
        if (n->object->model != 0 && !(n->object->evalflags & 8)) {
            if (n->draw != 0) n->draw(n->object->model);
            else draw(n->object->model);
        }
        if (n->child != 0) model_nodes_walk_motion(n->child, draw, arg);
        njPopMatrixEx();
        n = n->sibling;
    } while (n != 0);
}

/* 8C07AE70: draws a model part by part at a frame of one of its motions */
Sint32 model_draw_nodes_motion(Float frame, Uint32 flags, Uint32 id, ModelNode *nodes, void *arg, Sint32 motion)
{
    Sint32 r;

    r = model_begin(flags, banks[id >> 16].models[id & 0xFFFF].tex[(flags >> 16) & 1],
                    banks[id >> 16].models[id & 0xFFFF].object);
    if (r != 0) return r;
    njStartMotionObj(banks[id >> 16].models[id & 0xFFFF].motions[motion], frame);
    model_nodes_walk_motion(nodes, model_draw_model[flags & 15], arg);
    return 0;
}

/* 8C07AF18: draws a model whole at a frame of one of its motions */
Sint32 model_draw_motion(Float frame, Uint32 flags, Uint32 id, Sint32 motion)
{
    NJS_CNK_OBJECT *obj = banks[id >> 16].models[id & 0xFFFF].object;
    Sint32 r;

    r = model_begin(flags, banks[id >> 16].models[id & 0xFFFF].tex[(flags >> 16) & 1], obj);
    if (r != 0) return r;
    model_draw_motion_fn[flags & 15](obj, banks[id >> 16].models[id & 0xFFFF].motions[motion], frame);
    return 0;
}
