/* nj_misc2.c: small routines of Ninja's: the constant attributes and material (njSetConstantAttr, njSetConstantMaterial),
   the shape list (njInitShape, njSetShapeList), the chunk model drawn with motion at the Easy multi-model draw
   (njCnkEasyDrawShapeMotion), the camera set-up (njSetCamera, and FUN_8c058d14, the logo's camera), and njExitSystem.
   The drawing, motion and Kamui routines are called, not decompiled. */
#include "sdk.h"
#include "nj_cnk_multi.h"

/* the routines these call (other files, or not yet ported); the Kamui callbacks are set and cleared by njExitSystem */
void kmSetEORCallback(void (*f)(void), Uint32 a);                /* 8C033920: the callback and its second word (0) */
void kmSetEndOfVertexCallback(void (*f)(void), Uint32 a);        /* 8C0338E0 */
void kmSetHSyncCallback(void (*f)(void), Uint32 a);              /* 8C033A60 */
void kmUnloadDevice(void);                                       /* 8C0344E0 */
void FUN_8c058bdc(void *obj, void *table, void **outs, Float frame);   /* 8C058BDC: the logo's motion (not ported); fr4 is frame */

/* the globals: the constant attributes and material (nj_system.c owns them), the camera's up vector (game ROM), the
   shape buffer and list (this file's), and the system flags (nj_system.c's) */
extern Uint32 _nj_constant_attr_and_;             /* 8C11EB88 */
extern Uint32 _nj_constant_attr_or_;              /* 8C11EB8C */
extern NJS_ARGB _nj_constant_material_;           /* 8C11EB90 */
extern NJS_VECTOR nj_camera_up;                   /* 8C0D7A54: (0, 1, 0) */
extern Uint32 nj_inited;                          /* 8C0DA6F0 */
extern Uint32 nj_in_frame;                        /* 8C0DA6F4 */

void *nj_shape_buf;                               /* 8C11F118: the buffer njInitShape was given */
const NJS_CSHAPELIST *nj_shape_list;              /* 8C11F11C: the shape list (njSetShapeList) */

/* 8C055B66: the constant attributes' AND and OR (the Kamui attributes every vertex gets) */
void njSetConstantAttr(Uint32 and_attr, Uint32 or_attr)
{
    _nj_constant_attr_and_ = and_attr;
    _nj_constant_attr_or_ = or_attr;
}

/* 8C055B70: the constant material (four floats: a, r, g, b) copied from mat */
void njSetConstantMaterial(NJS_ARGB *mat)
{
    _nj_constant_material_ = *mat;
}

/* 8C05AED2: the shape list the shapes are drawn from */
void njSetShapeList(const NJS_CSHAPELIST *shape_list)
{
    nj_shape_list = shape_list;
}

/* 8C05AEB4: the shape buffer: its address kept, and the first word of it cleared once for each 16 bytes of size
   (the game's loop writes the first word each time: it does not step through the buffer) */
void njInitShape(void *buf, Sint32 size)
{
    Sint32 n = (Sint32)((Uint32)size >> 4);
    Sint32 i = 0;

    nj_shape_buf = buf;
    if (n > 0) {
        do {
            i++;
            *(Uint32 *)buf = 0;
        } while (i < n);
    }
}

/* 8C043B88: a chunk model drawn with a motion: its frame for both the motion and the shape (njCnkDrawShapeMotion),
   through the Easy multi-model draw */
void njCnkEasyDrawShapeMotion(const NJS_CNK_OBJECT *object, const NJS_MOTION *motion, const NJS_MOTION *shape,
                              Float frame)
{
    njCnkDrawShapeMotion(object, motion, shape, frame, frame, njCnkEasyMultiDrawModel);
}

/* 8C05D30E: the camera set up: the view looks from the camera's position to its centre (the camera's vector added to
   the position, or, for type 2, the vector itself), up being (0, 1, 0); then its roll (njRotateZCameraEx) and its
   perspective angle (njSetPerspective, the camera's word at +0x1A) */
void njSetCamera(const NJS_CAMERA *camera)
{
    NJS_POINT3 centre;

    if (camera->type == 2) {
        centre.x = camera->vx;
        centre.y = camera->vy;
        centre.z = camera->vz;
    } else {
        centre.x = camera->px + camera->vx;
        centre.y = camera->py + camera->vy;
        centre.z = camera->pz + camera->vz;
    }
    njCameraExLookAt((const NJS_POINT3 *)camera, &centre, &nj_camera_up);
    njRotateZCameraEx(camera->roll);
    njSetPerspective(camera->ang);
}

/* 8C058D14: the logo's camera: the object's type word (+0x1C) is the camera's type; FUN_8c058bdc sets the camera's
   position, vector, roll and angle (its four pointers, into the camera), with the frame (fr4, passed on as it is), and
   then the camera is set (njSetCamera). The camera is a local of this routine. */
void FUN_8c058d14(void *obj, void *table, Float frame)
{
    NJS_CAMERA cam;
    void *outs[4];

    outs[0] = &cam.px;
    outs[1] = &cam.vx;
    outs[2] = &cam.roll;
    outs[3] = &cam.ang;
    cam.type = ((Uint32 *)obj)[7];
    FUN_8c058bdc(obj, table, outs, frame);
    njSetCamera(&cam);
}

/* 8C05BD42: the system shut down: the Kamui callbacks cleared, the frame ended first if one is being drawn (njRender),
   the device unloaded, and nj_inited cleared */
void njExitSystem(void)
{
    kmSetEORCallback(0, 0);
    kmSetEndOfVertexCallback(0, 0);
    kmSetHSyncCallback(0, 0);
    if (nj_in_frame == 1)
        njRender();
    kmUnloadDevice();
    nj_inited = 0;
}
