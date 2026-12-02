/* own_misc.c: small things the game asks of the library, the port's own (OWNLIB_PLAN.md), in place of
   match/src/nj_misc2.c, nj_3d_fog.c and nj_fade.c: the constant material and attributes a draw may be made with, the
   camera set, a model drawn with a motion and a shape, the fog's table, colour and switch, the fade, the library
   shut down.

   The fog is the PowerVR's table fog: 128 levels by depth (the depth's exponent picks sixteen of them, its mantissa's
   top bits one), which host/kamui.c hands the renderer; the library's part is to make the table for a near and a far
   distance. A fade is the same table with every level the same. */
#include "sdk.h"
#include "nj_draw2d.h"

extern Uint32 _nj_constant_attr_and_, _nj_constant_attr_or_;
extern NJS_ARGB _nj_constant_material_;
extern NJS_VECTOR nj_camera_up;             /* (0, 1, 0), in the game's image */
extern Uint32 nj_inited, nj_in_frame;
void *nj_shape_buf;
const NJS_CSHAPELIST *nj_shape_list;

Sint32 njCnkEasyMultiDrawModel(NJS_CNK_MODEL *model);
void njCnkDrawShapeMotion(const NJS_CNK_OBJECT *object, const NJS_MOTION *motion, const NJS_MOTION *shape, Float frame,
                          Float sframe, Sint32 (*pDrawFunc)(NJS_CNK_MODEL *cnkmodel));
void FUN_8c058bdc(void *camera, void *motion, void **outs, Float frame);    /* own_motion.c: the camera's motion */
void njFogMode(Uint32 mode);
void njCameraExLookAt(const NJS_POINT3 *eye, const NJS_POINT3 *centre, const NJS_VECTOR *up);
void njRotateZCameraEx(Angle ang);
int kmSetFogDensity(Uint32 density), kmSetFogTableColor(Uint32 argb), kmSetFogTable(Float *table);
int kmSetEORCallback(void (*f)(void), void *arg), kmSetEndOfVertexCallback(void (*f)(void), void *arg);
int kmSetHSyncCallback(void (*f)(void), void *arg);
void kmUnloadDevice(void);

/* ---- what a model's draw may be made with ---- */

/* every strip chunk's attributes ANDed and ORed with these (when the mode flags ask for it) */
void njSetConstantAttr(Uint32 and_attr, Uint32 or_attr)
{
    _nj_constant_attr_and_ = and_attr;
    _nj_constant_attr_or_ = or_attr;
}

/* the colour that stands for, or is added to, every material's diffuse (as the mode flags ask) */
void njSetConstantMaterial(NJS_ARGB *mat)
{
    _nj_constant_material_ = *mat;
}

void njSetShapeList(const NJS_CSHAPELIST *shape_list)
{
    nj_shape_list = shape_list;
}

/* the shapes' buffer (the arcade's clears its first word, once for every 16 bytes of size) */
void njInitShape(void *buf, Sint32 size)
{
    nj_shape_buf = buf;
    if ((Uint32)size >> 4 > 0)
        *(Uint32 *)buf = 0;
}

void njCnkEasyDrawShapeMotion(const NJS_CNK_OBJECT *object, const NJS_MOTION *motion, const NJS_MOTION *shape,
                              Float frame)
{
    njCnkDrawShapeMotion(object, motion, shape, frame, frame, njCnkEasyMultiDrawModel);
}

/* ---- the camera ---- */

/* the view from the camera's place towards where it looks (its vector from its place, or for type 2 a point), up
   being up; rolled; with its angle of view */
void njSetCamera(const NJS_CAMERA *camera)
{
    NJS_POINT3 at;

    at.x = camera->vx, at.y = camera->vy, at.z = camera->vz;
    if (camera->type != 2)
        at.x = camera->px + at.x, at.y = camera->py + at.y, at.z = camera->pz + at.z;
    njCameraExLookAt((const NJS_POINT3 *)camera, &at, &nj_camera_up);
    njRotateZCameraEx(camera->roll);
    njSetPerspective(camera->ang);
}

/* a camera object at a frame of its motion, set */
void FUN_8c058d14(void *obj, void *motion, Float frame)
{
    NJS_CAMERA cam;
    void *outs[4];

    outs[0] = &cam.px, outs[1] = &cam.vx, outs[2] = &cam.roll, outs[3] = &cam.ang;
    cam.type = ((const NJS_CAMERA *)obj)->type;
    FUN_8c058bdc(obj, motion, outs, frame);
    njSetCamera(&cam);
}

/* ---- fog and fade ---- */

/* the table for fog beginning at depth n and complete at f (both negative, as the view's z). The PowerVR looks a
   depth up by its exponent and the top four bits of its mantissa: entry i stands for the depth
   2^(i / 16) * (16 + i % 16) / 16 times a scale, which the density register carries. With the far depth as the
   scale, the entries run from the far depth down, and each is how clear the air is there: 1 less its way from the
   near depth to the far */
void njGenerateFogTable3(NJS_FOG_TABLE fog, Float n, Float f)
{
    Float far = -f, top, depth;
    Uint32 density = 0x8010;
    Sint32 i, clear = 0;

    if (!(-65535.0f > n)) {
        int e;
        Float mant = frexpf(far, &e);
        density = (Uint32)((Sint32)(mant * 65536.0f) & 0xFF00) | (Uint32)(Sint32)(Sint8)(e - 1);
    }
    kmSetFogDensity(density);
    top = f / 256.0f > n ? far : 1.0f;
    for (i = 0; i < 128; i++) {
        depth = top / (((Float)(1 << (i >> 4)) * ((Float)(i & 15) + 16.0f)) / 16.0f);
        fog[i] = depth;
        if (depth > -n)
            clear++;                    /* (the entries past the near depth) */
    }
    if (top == far) {
        Float band = fog[clear] + f;
        for (i = 0; i < clear; i++)
            fog[i] = 1.0f - (fog[i] + f) / band;
        for (; i < 128; i++)
            fog[i] = 0.0f;
    }
}

void njSetFogColor(Uint32 c) { kmSetFogTableColor(c); }
void njSetFogTable(NJS_FOG_TABLE fog) { kmSetFogTable(fog); }
void njFogEnable(void) { njFogMode(0); }

/* the fade is drawn as fog: on, off, and every level of the table at f */
void njFadeEnable(void) { njFogMode(0); }
void njFadeDisable(void) { njFogMode(0x800000); }

void njExecuteFade(Float f)
{
    NJS_FOG_TABLE table;
    Sint32 i;

    for (i = 0; i < 128; i++)
        table[i] = f;
    kmSetFogTable(table);
}

/* ---- the end ---- */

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
