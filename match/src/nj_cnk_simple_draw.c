/* nj_cnk_simple_draw.c: the Simple chunk model's draw routines, for the object tree and one model. njCnkSimpleDrawModel
   (8C042CDA) is the single-light model draw: with the clip flag (nj_flags bit 8) and a radius, a model off the view is left
   out (returns -1); else the vertex list (to the vertex buffer) and the polygon list, with the Simple single-light set's
   routines (njCnkSimpleVlist, njCnkSimplePlist in nj_cnk_simple_list.c). njCnkSimpleMultiDrawModel (8C0438F2) is the
   multi-light one, the model draw of njCnkSimpleMultiDrawObject (8C0439A8), which hands it to njCnkTransformObject. Its
   shape is the Easy multi-light one's (nj_cnk_mplist.c): the same clip, then the depth queue is on when nj_flags bit 6 is set
   and the model's centre (in view space) plus its radius is deeper than the depth queue's start; then the vertex list and
   the polygon list, with the Simple multi-light set's routines. */
#include "sdk.h"
#include "nj_cnk_multi.h"
#include "nj_cnk_simple.h"

extern void *_nj_vertex_buf_;               /* 8C11EB78: the screen vertices (6 words each) */
Sint32 njCnkSimpleMultiVlist(Sint16 *list, Float *vbuf);       /* 8C043792 */
void njCnkSimpleMultiPlist(Sint16 *p, Sint32 near, Float *vbuf); /* 8C042D6C */
void njCnkTransformObject(NJS_CNK_OBJECT *obj, Sint32 (*draw)(NJS_CNK_MODEL *));
Sint32 njCnkSimpleMultiDrawModel(NJS_CNK_MODEL *model);

/* 8C042CDA: njCnkSimpleDrawModel(model): the model draw of the Simple single-light set: off the view (the clip flag, nj_flags
   bit 8, and a radius) returns -1; else the vertex list (njCnkSimpleVlist, to the vertex buffer) and the polygon list
   (njCnkSimplePlist with the near count). Returns 0. */
Sint32 njCnkSimpleDrawModel(NJS_CNK_MODEL *model)
{
    Float *vbuf;

    if ((nj_flags & 0x100) && model->r > 0.0f) {
        if (njCnkModelClip(model) != 0)
            return -1;
    }
    vbuf = (Float *)_nj_vertex_buf_;
    if (model->vlist != 0)
        njCnkSimpleVlist((Sint16 *)model->vlist, vbuf);
    if (model->plist != 0)
        njCnkSimplePlist(model->plist, nj_cnk_near, vbuf);
    return 0;
}

/* 8C0438F2: njCnkSimpleMultiDrawModel(model): the model draw of njCnkSimpleMultiDrawObject: with the clip flag (nj_flags
   bit 8) and a radius, a model off the view is left out (returns -1); else the depth queue is on when nj_flags bit 6 is set
   and the model's centre (in view space) plus its radius is deeper than the depth queue's start; the vertex list (to the
   vertex buffer) and the polygon list. Returns 0. */
Sint32 njCnkSimpleMultiDrawModel(NJS_CNK_MODEL *model)
{
    NJS_POINT3 c;
    Float *vbuf;

    if ((nj_flags & 0x100) && model->r > 0.0f) {
        if (njCnkModelClip(model) != 0)
            return -1;
    }
    nj_cnk_dq.on = 0;
    if (nj_flags & 0x40) {
        njCalcPoint(0, &model->center, &c);
        if (nj_cnk_dq.near_z < c.z + model->r)
            nj_cnk_dq.on = 1;
    }
    vbuf = (Float *)_nj_vertex_buf_;
    if (model->vlist != 0)
        njCnkSimpleMultiVlist((Sint16 *)model->vlist, vbuf);
    if (model->plist != 0)
        njCnkSimpleMultiPlist(model->plist, nj_cnk_near, vbuf);
    return 0;
}

/* 8C0439A8: njCnkSimpleMultiDrawObject(object): the object tree's draw with the Simple multi-light model draw (the
   routine is a jump: the object and the draw routine's address go to njCnkTransformObject) */
void njCnkSimpleMultiDrawObject(NJS_CNK_OBJECT *object)
{
    njCnkTransformObject(object, njCnkSimpleMultiDrawModel);
}

/* 8C042D30: njCnkSimpleDrawObject(object): the object tree's draw with the Simple chunk model draw (a jump: the object
   and njCnkSimpleDrawModel go to njCnkTransformObject) */
void njCnkSimpleDrawObject(NJS_CNK_OBJECT *object)
{
    njCnkTransformObject(object, njCnkSimpleDrawModel);
}
