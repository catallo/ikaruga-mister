/* tween.c: tasks that take a variable from its value to another over some frames, eased by a cosine */
#include "sdk.h"
#include "task.h"
#include "tween.h"

/* 8C07FE54: an integer's tween, each frame. It waits for its lock to be free and takes it, then moves the
   variable from where it was to the end value along half a cosine; at the end it sets the end value, lets the
   lock go (unless tween_int_end is to do it) and ends */
void tween_int_update(Tween *w)
{
    Float c;

    switch (w->state) {
    case 0:
        if (w->lock != 0) {
            if (*w->lock != 0) return;
            *w->lock = 1;
        }
        w->from.i = *(Sint32 *)w->var;
        w->phase = 0;
        w->state++;
    case 1:
        w->phase += w->step;
        if (w->phase < 0) {
            *(Sint32 *)w->var = w->to.i;
            if (!(w->flags & 0x80) && w->lock != 0) *w->lock = 0;
            task_end(w);
        } else {
            c = (njCos(w->phase) + 1.0f) * 0.5f;
            *(Sint32 *)w->var = (Float)w->to.i * (1.0f - c) + (Float)w->from.i * c;
        }
        break;
    }
}

/* 8C07FF04: as a tween made with flag 0x80 is removed: its lock is let go */
void tween_int_end(Tween *w)
{
    if (w->lock != 0) *w->lock = 0;
}

/* 8C07FF14: starts an integer's tween: *var goes to `to` in `frames` frames (lock: 0, or a byte that keeps
   tweens of one variable one after the other). Returns the work, 0 if there was no room */
Tween *tween_int_start(Uint8 flags, Uint8 *lock, Sint32 *var, Sint32 to, Uint32 frames)
{
    Tween *w = task_create((void (*)(void *))tween_int_update, 0, sizeof(Tween), 5);

    if (w != 0) {
        if (flags & 0x80) ((Task *)w - 1)->end = (void (*)(void *))tween_int_end;
        w->flags = flags;
        w->state = 0;
        w->lock = lock;
        w->var = var;
        w->to.i = to;
        w->step = 0x8000 / frames;
    }
    return w;
}

/* 8C07FF88: a float's tween, each frame: as tween_int_update, but nothing is written while the variable is at
   the end value already */
void tween_float_update(Tween *w)
{
    Float c;

    switch (w->state) {
    case 0:
        if (w->lock != 0) {
            if (*w->lock != 0) return;
            *w->lock = 1;
        }
        w->from.f = *(Float *)w->var;
        w->phase = 0;
        w->state++;
    case 1:
        w->phase += w->step;
        if (w->phase < 0) {
            *(Float *)w->var = w->to.f;
            if (!(w->flags & 0x80) && w->lock != 0) *w->lock = 0;
            task_end(w);
        } else if (*(Float *)w->var != w->to.f) {
            c = (njCos(w->phase) + 1.0f) * 0.5f;
            *(Float *)w->var = w->to.f * (1.0f - c) + w->from.f * c;
        }
        break;
    }
}

/* 8C080048: as tween_int_end, for a float's tween */
void tween_float_end(Tween *w)
{
    if (w->lock != 0) *w->lock = 0;
}

/* 8C080058: starts a float's tween: *var goes to `to` in `frames` frames. Returns the work or 0 */
Tween *tween_float_start(Float to, Uint8 flags, Uint8 *lock, Float *var, Uint32 frames)
{
    Tween *w = task_create((void (*)(void *))tween_float_update, 0, sizeof(Tween), 5);

    if (w != 0) {
        if (flags & 0x80) ((Task *)w - 1)->end = (void (*)(void *))tween_float_end;
        w->flags = flags;
        w->state = 0;
        w->lock = lock;
        w->var = var;
        w->to.f = to;
        w->step = 0x8000 / frames;
    }
    return w;
}
