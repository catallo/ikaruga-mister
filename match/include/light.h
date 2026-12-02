/* light.h: the lights of the 3D models (match/src/light.c). One directional light, whose direction is two angles
   turned by the camera's each frame, with a colour, an intensity and an ambient level; it is given each frame to
   all four of Ninja's chunk-model drawing modes (Easy, Simple, EasyMulti, SimpleMulti). In the Multi modes it is
   light 1, light 2 is a point light an effect may switch on (light_point), and lights 3-6 are point lights added
   for one frame (light_add). A task can move the directional light's numbers to new ones over time. */
#ifndef LIGHT_H
#define LIGHT_H

#include "sdk.h"

typedef struct LightSet {           /* 0x34 bytes: the directional light's numbers, as the stages give them */
    Angle ax, ay;                   /* its direction */
    Float r, g, b;                  /* its colour in the Easy and Simple modes */
    Float inten, ambient;           /* intensity and ambient level in the Easy and Simple modes */
    Float mr, mg, mb;               /* its colour in the Multi modes */
    Float ar, ag, ab;               /* the ambient colour in the Multi modes */
} LightSet;

typedef struct Light {              /* 0x40 bytes */
    Angle ax, ay;
    NJS_VECTOR dir;                 /* the direction in the view, worked out from the angles by light_view */
    Float r, g, b;
    Float inten, ambient;
    Float mr, mg, mb;
    Float ar, ag, ab;
} Light;

typedef struct LightFade {          /* the work of the task that changes the light over time, 0x70 bytes */
    LightSet from, to;
    Float t;                        /* 0 to 1 */
    Float step;
} LightFade;

extern Light light;
extern Uint8 light_count;           /* point lights added this frame (0-4) */
extern Uint8 light_kind[4];         /* light_add's first argument for each */
extern NJS_VECTOR light_axis;

void light_view(Angle ax, Angle ay, Angle az, Angle ay2);
void light_matrices(Uint8 modes);
void light_frame(void);
void light_init(void);
void light_count_reset(void);
void light_add(Uint8 kind, NJS_POINT3 *pos, Float *color, Float nrange, Float frange);
void light_point(Sint32 modes, NJS_POINT3 *pos, Float *color, Float nrange, Float frange);
void light_point_off(Uint8 modes);
void light_lerp(Float t, LightSet *from, LightSet *to);
void light_fade_update(LightFade *f);
void light_fade_start(LightSet *from, LightSet *to, Uint32 frames);
void light_fade_to(LightSet *to, Uint32 frames);

#endif
