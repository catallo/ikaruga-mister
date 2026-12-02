/* light.c: the lights of the 3D models */
#include "sdk.h"
#include "task.h"
#include "light.h"

/* Ninja's chunk-model light routines, not named in names_sdk.tsv yet. By their arguments and their order in
   memory they are the EasyMulti and SimpleMulti sets of <NjCnkEasyM.h> and <NjCnkSimpleM.h>, and the Easy and
   Simple modes' three (njCnkSetSimpleLightColor, between two of them, is named). */
void FUN_8c04173c(Float x, Float y, Float z);                   /* njCnkSetEasyLight */
void FUN_8c04174a(Float inten, Float ambient);                  /* njCnkSetEasyLightIntensity */
void FUN_8c041758(Float r, Float g, Float b);                   /* njCnkSetEasyLightColor */
void FUN_8c0423f8(Float x, Float y, Float z);                   /* njCnkSetSimpleLight */
void FUN_8c042406(Float inten, Float ambient);                  /* njCnkSetSimpleLightIntensity */
void FUN_8c03d954(Int num);                                     /* njCnkSetEasyMultiLight */
void FUN_8c03d976(Int light, Int flag);                         /* njCnkSetEasyMultiLightSwitch */
void FUN_8c03d9ae(Float ar, Float ag, Float ab);                /* njCnkSetEasyMultiAmbient */
void FUN_8c03d9bc(Int light, Float lr, Float lg, Float lb);     /* njCnkSetEasyMultiLightColor */
void FUN_8c03d9d4(Int light, Float vx, Float vy, Float vz);     /* njCnkSetEasyMultiLightVectorEx */
void FUN_8c03da0c(Int light, Float px, Float py, Float pz);     /* njCnkSetEasyMultiLightPoint */
void FUN_8c03da3e(Int light, Float nrange, Float frange);       /* njCnkSetEasyMultiLightRange */
void FUN_8c03da56(void);                                        /* njCnkSetEasyMultiLightMatrices */
void FUN_8c043d1c(Int num);                                     /* njCnkSetSimpleMultiLight */
void FUN_8c043d3e(Int light, Int flag);                         /* njCnkSetSimpleMultiLightSwitch */
void FUN_8c043d76(Float ar, Float ag, Float ab);                /* njCnkSetSimpleMultiAmbient */
void FUN_8c043d84(Int light, Float lr, Float lg, Float lb);     /* njCnkSetSimpleMultiLightColor */
void FUN_8c043d9c(Int light, Float vx, Float vy, Float vz);     /* njCnkSetSimpleMultiLightVectorEx */
void FUN_8c043dd4(Int light, Float px, Float py, Float pz);     /* njCnkSetSimpleMultiLightPoint */
void FUN_8c043e06(Int light, Float nrange, Float frange);       /* njCnkSetSimpleMultiLightRange */
void FUN_8c043e1e(void);                                        /* njCnkSetSimpleMultiLightMatrices */

NJS_VECTOR light_axis = { 0.0f, 0.0f, -1.0f };

/* 8C07CDA8: the light's direction in the view, from its two angles and the camera's four (the camera's task
   calls it each frame) */
void light_view(Angle ax, Angle ay, Angle az, Angle ay2)
{
    njPushMatrixEx();
    njUnitMatrix(0);
    njRotateZ(0, -0x4000);
    njRotateZ(0, -az);
    njRotateY(0, -ay2);
    njRotateX(0, -ax);
    njRotateY(0, -ay);
    njRotateY(0, light.ay);
    njRotateX(0, light.ax);
    njCalcPointEx(&light_axis, &light.dir);
    njPopMatrixEx();
}

/* 8C07CE50: the Multi modes' lights through the screen's quarter turn (1: EasyMulti, 2: SimpleMulti) */
void light_matrices(Uint8 modes)
{
    njPushMatrixEx();
    njUnitMatrix(0);
    njRotateZ(0, -0x4000);
    if (modes & 1) FUN_8c03da56();
    if (modes & 2) FUN_8c043e1e();
    njPopMatrixEx();
}

/* 8C07CEBC: each frame, after njStartDraw: the directional light to all four modes */
void light_frame(void)
{
    FUN_8c04173c(light.dir.x, light.dir.y, light.dir.z);
    FUN_8c041758(light.r, light.g, light.b);
    FUN_8c04174a(light.inten, light.ambient);
    FUN_8c0423f8(light.dir.x, light.dir.y, light.dir.z);
    njCnkSetSimpleLightColor(light.r, light.g, light.b);
    FUN_8c042406(light.inten, light.ambient);
    FUN_8c03d954(light_count + 2);
    FUN_8c03d9ae(light.ar, light.ag, light.ab);
    FUN_8c03d9d4(1, light.dir.x, light.dir.y, light.dir.z);
    FUN_8c03d9bc(1, light.mr, light.mg, light.mb);
    FUN_8c03d976(0, 1);
    FUN_8c03d976(2, 0);
    FUN_8c043d1c(light_count + 2);
    FUN_8c043d76(light.ar, light.ag, light.ab);
    FUN_8c043d9c(1, light.dir.x, light.dir.y, light.dir.z);
    FUN_8c043d84(1, light.mr, light.mg, light.mb);
    FUN_8c043d3e(0, 1);
    FUN_8c03d976(2, 0);         /* the EasyMulti one again, as the game has it */
    light_matrices(3);
}

/* 8C07D054: the light as a scene starts with it */
void light_init(void)
{
    light.ax = 0;
    light.ay = 0;
    light.r = 1.0f;
    light.g = 1.0f;
    light.b = 1.0f;
    light.inten = 1.0f;
    light.ambient = 0.25f;
    light.mr = 1.0f;
    light.mg = 1.0f;
    light.mb = 1.0f;
    light.ar = 0.24f;
    light.ag = 0.24f;
    light.ab = 0.24f;
}

/* 8C07D0B4: no added point lights (each frame) */
void light_count_reset(void)
{
    light_count = 0;
}

/* 8C07D0C0: one more point light for this frame, up to 4 (lights 3-6 of both Multi modes) */
void light_add(Uint8 kind, NJS_POINT3 *pos, Float *color, Float nrange, Float frange)
{
    if (light_count != 4) {
        light_kind[light_count] = kind;
        FUN_8c03da0c(light_count + 3, pos->x, pos->y, pos->z);
        FUN_8c03d9bc(light_count + 3, color[0], color[1], color[2]);
        FUN_8c03da3e(light_count + 3, nrange, frange);
        FUN_8c043dd4(light_count + 3, pos->x, pos->y, pos->z);
        FUN_8c043d84(light_count + 3, color[0], color[1], color[2]);
        FUN_8c043e06(light_count + 3, nrange, frange);
        light_count++;
    }
}

/* 8C07D194: light 2 as a point light, switched on (modes 1: EasyMulti, 2: SimpleMulti) */
void light_point(Sint32 modes, NJS_POINT3 *pos, Float *color, Float nrange, Float frange)
{
    Uint8 m = modes;

    if (m & 1) {
        FUN_8c03da0c(2, pos->x, pos->y, pos->z);
        FUN_8c03d9bc(2, color[0], color[1], color[2]);
        FUN_8c03da3e(2, nrange, frange);
        FUN_8c03d976(2, 1);
    }
    if (m & 2) {
        FUN_8c043dd4(2, pos->x, pos->y, pos->z);
        FUN_8c043d84(2, color[0], color[1], color[2]);
        FUN_8c043e06(2, nrange, frange);
        FUN_8c043d3e(2, 1);
    }
    light_matrices(modes);
}

/* 8C07D26C: light 2 off */
void light_point_off(Uint8 modes)
{
    if (modes & 1) FUN_8c03d976(2, 0);
    if (modes & 2) FUN_8c043d3e(2, 0);
}

/* 8C07D2A0: the light a part t of the way from one set of numbers to another */
void light_lerp(Float t, LightSet *from, LightSet *to)
{
    Float s = 1.0f - t;

    light.ax = (Angle)((Float)from->ax * s + (Float)to->ax * t);
    light.ay = (Angle)((Float)from->ay * s + (Float)to->ay * t);
    light.inten = from->inten * s + to->inten * t;
    light.ambient = from->ambient * s + to->ambient * t;
    light.r = from->r * s + to->r * t;
    light.g = from->g * s + to->g * t;
    light.b = from->b * s + to->b * t;
    light.mr = from->mr * s + to->mr * t;
    light.mg = from->mg * s + to->mg * t;
    light.mb = from->mb * s + to->mb * t;
    light.ar = from->ar * s + to->ar * t;
    light.ag = from->ag * s + to->ag * t;
    light.ab = from->ab * s + to->ab * t;
}

/* 8C07D3D8: the task that changes the light over time */
void light_fade_update(LightFade *f)
{
    f->t += f->step;
    if (f->t >= 1.0f) {
        light.ax = f->to.ax;
        light.ay = f->to.ay;
        light.inten = f->to.inten;
        light.ambient = f->to.ambient;
        light.r = f->to.r;
        light.g = f->to.g;
        light.b = f->to.b;
        light.mr = f->to.mr;
        light.mg = f->to.mg;
        light.mb = f->to.mb;
        light.ar = f->to.ar;
        light.ag = f->to.ag;
        light.ab = f->to.ab;
        task_end(f);
    } else {
        light_lerp(f->t, &f->from, &f->to);
    }
}

/* 8C07D4A0: changes the light from one set of numbers to another over a number of frames */
void light_fade_start(LightSet *from, LightSet *to, Uint32 frames)
{
    LightFade *f;

    f = task_create((void (*)(void *))light_fade_update, 0, sizeof(LightFade), 0);
    if (f != 0) {
        f->t = 0.0f;
        f->step = 1.0f / (Float)frames;
        f->from = *from;
        f->to = *to;
    }
}

/* 8C07D560: changes the light from what it is now */
void light_fade_to(LightSet *to, Uint32 frames)
{
    LightSet now;

    now.ax = light.ax;
    now.ay = light.ay;
    now.r = light.r;
    now.g = light.g;
    now.b = light.b;
    now.inten = light.inten;
    now.ambient = light.ambient;
    now.mr = light.mr;
    now.mg = light.mg;
    now.mb = light.mb;
    now.ar = light.ar;
    now.ag = light.ag;
    now.ab = light.ab;
    light_fade_start(&now, to, frames);
}
