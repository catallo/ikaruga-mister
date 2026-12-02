/* fog_lerp.c: the stage's fog moved over frames: fog_lerp gives the fog's values at a point between two sets, the
   task (fog_lerp_update) runs that each frame and sets the fog, and fog_fade_to starts one from the fog as it is. */
#include "sdk.h"
#include "task.h"
#include "fog.h"
#include "fog_lerp.h"

/* a value of a colour as the game clamps it: the low 16 bits as a short, below 0 is 0, from 0x100 up is 0xFF */
#define FOG_BYTE(i) ((Sint16)(i) < 0x100 ? ((Sint16)(i) < 0 ? 0 : (Uint8)(i)) : 0xFF)

/* 8C086854: the fog's values at t (0 is from, 1 is to), into the stage's fog. Colours as bytes, the range and the
   fade as floats */
void fog_lerp(Float t, Float *from, Float *to)
{
    Float u = 1.0f - t;

    FOG_STATE.rgb[0] = FOG_BYTE((Sint32)(to[0] * t + from[0] * u));
    FOG_STATE.rgb[1] = FOG_BYTE((Sint32)(to[1] * t + from[1] * u));
    FOG_STATE.rgb[2] = FOG_BYTE((Sint32)(to[2] * t + from[2] * u));
    FOG_STATE.range_near = to[3] * t + from[3] * u;
    FOG_STATE.range_far = to[4] * t + from[4] * u;
    FOG_STATE.fade = to[5] * t + from[5] * u;
}

/* 8C08693C: the fog task's update: t goes up by its step; up to 1 the fog is lerped, past it the fog is set to
   the end values and the task ends. Then the fog's range, colour and fade are given to Ninja (every frame) */
void fog_lerp_update(FogLerp *w)
{
    w->t += w->step;
    if (w->t <= 1.0f) {
        fog_lerp(w->t, w->from, &w->to[0]);
    } else {
        FOG_STATE.rgb[0] = (Uint8)(Sint32)w->to[0];
        FOG_STATE.rgb[1] = (Uint8)(Sint32)w->to[1];
        FOG_STATE.rgb[2] = (Uint8)(Sint32)w->to[2];
        FOG_STATE.range_near = w->to[3];
        FOG_STATE.range_far = w->to[4];
        FOG_STATE.fade = w->to[5];
        task_end(w);
    }
    fog_range(FOG_STATE.range_near, FOG_STATE.range_far);
    fog_color(FOG_STATE.rgb[0] & 0xFF, FOG_STATE.rgb[1] & 0xFF, FOG_STATE.rgb[2] & 0xFF);
    fog_fade_set(FOG_STATE.fade);
}

/* 8C086A40: a fog change task (work 0x38, list 5, update fog_lerp_update): from one set of values to another
   over frames (its step is 1 over the frames; a negative count is read as an unsigned one) */
void fog_lerp_create(Float *from, Float *to, Sint32 frames)
{
    FogLerp *w;
    Float f;
    Sint32 i;

    w = (FogLerp *)task_create((void (*)(void *))fog_lerp_update, 0, sizeof(FogLerp), 5);
    if (w != 0) {
        w->t = 0.0f;
        f = (Float)frames;
        if (f < 0.0f) f += 4.2949673e9f;
        w->step = 1.0f / f;
        for (i = 0; i < 6; i++) w->from[i] = from[i];
        for (i = 0; i < 6; i++) w->to[i] = to[i];
    }
}

/* 8C086AC8: the fog from its present values to to[] over frames */
void fog_fade_to(Float *to, Sint32 frames)
{
    Float from[6];

    from[0] = (Float)FOG_STATE.rgb[0];
    from[1] = (Float)FOG_STATE.rgb[1];
    from[2] = (Float)FOG_STATE.rgb[2];
    from[3] = FOG_STATE.range_near;
    from[4] = FOG_STATE.range_far;
    from[5] = FOG_STATE.fade;
    fog_lerp_create(from, to, frames);
}
