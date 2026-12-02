/* nj_cnk_object.c: a chunk model's object tree: njCnkTransformObject walks it (each object's translation, rotation and
   scale on the matrix stack, then its model drawn by the routine it is given, its children, its siblings), and the
   DrawObject routines that give it the Easy and the Easy multi-light model draw. */
#include "sdk.h"
#include "nj_cnk.h"

Sint32 njCnkEasyMultiDrawModel(NJS_CNK_MODEL *model);

NJS_MATRIX nj_cnk_matrix;                   /* 8C11EAC8: the matrix an object with flag 0x800 keeps for a later one with 0x1000 */

/* 8C0551F4: njCnkSetRotate(m) (Sega's _njSetRotate: the test harness skips names that start with an underscore): the XMTRX's rotation (the first three elements of each of the first three columns) become the
   matrix m's; its other elements stay */
void njCnkSetRotate(NJS_MATRIX *m)
{
    Float x[16];
    Float *s = (Float *)m;

    njGetMatrix((NJS_MATRIX *)x);
    x[0] = s[0];
    x[1] = s[1];
    x[2] = s[2];
    x[4] = s[4];
    x[5] = s[5];
    x[6] = s[6];
    x[8] = s[8];
    x[9] = s[9];
    x[10] = s[10];
    njSetMatrix(0, (NJS_MATRIX *)x);
}

/* 8C055214: njCnkTransformObject(object, draw): for the object and each sibling: with evaluation flags (bit 0 no
   translation, 1 no rotation, 2 no scale, 3 no model, 4 no children, 5 rotate in the other order (njRotateEx's lv),
   8 the children only if the model was drawn (draw returned 0), 10 the rotation is a quaternion, 11 keep the matrix,
   12 take the kept matrix's rotation): when 0 to 2 are all set the matrix is left as it is, else it is pushed and the
   translation, rotation and scale put on; then the model is drawn (draw(model)), the children walked, the matrix popped. */
void njCnkTransformObject(NJS_CNK_OBJECT *obj, Sint32 (*draw)(NJS_CNK_MODEL *))
{
    Uint32 flags;
    Sint32 ret;

    do {
        flags = obj->evalflags;
        ret = 0;
        if (flags & 0x800)
            njGetMatrix(&nj_cnk_matrix);
        if ((flags & 7) == 7) {
            if ((flags & 8) == 0)
                ret = draw(obj->model);
            if ((flags & 0x10) == 0 && ((flags & 0x100) == 0 || ret == 0))
                njCnkTransformObject(obj->child, draw);
        } else {
            njPushMatrixEx();
            if ((flags & 1) == 0)
                njTranslateEx((NJS_VECTOR *)obj->pos);
            if ((flags & 2) == 0) {
                if (flags & 0x1000)
                    njCnkSetRotate(&nj_cnk_matrix);
                else if (flags & 0x400)
                    njQuaternionEx2(obj->re_quat, (Float *)obj->ang);
                else
                    njRotateEx(obj->ang, flags & 0x20);
            }
            if ((flags & 4) == 0)
                njScaleEx((NJS_VECTOR *)obj->scl);
            if ((flags & 8) == 0)
                ret = draw(obj->model);
            if ((flags & 0x10) == 0 && ((flags & 0x100) == 0 || ret == 0))
                njCnkTransformObject(obj->child, draw);
            njPopMatrixEx();
        }
        obj = obj->sibling;
    } while (obj != 0);
}

/* 8C041D2E: njCnkEasyDrawObject(object): the object tree drawn with the Easy chunk model draw */
void njCnkEasyDrawObject(NJS_CNK_OBJECT *object)
{
    njCnkTransformObject(object, njCnkEasyDrawModel);
}

/* 8C0423E8: njCnkEasyMultiDrawObject(object): the object tree drawn with the Easy multi-light chunk model draw */
void njCnkEasyMultiDrawObject(NJS_CNK_OBJECT *object)
{
    njCnkTransformObject(object, njCnkEasyMultiDrawModel);
}
