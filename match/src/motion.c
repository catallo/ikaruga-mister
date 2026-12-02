/* motion.c: stepping through a model's motion */
#include "sdk.h"
#include "model.h"
#include "motion.h"

/* 8C07CC20: the last frame of motion n of a model (id: bank << 16 | model) */
Float motion_last(Uint32 id, Sint32 n)
{
    return (Float)banks[id >> 16].models[id & 0xFFFF].motions[n]->nbFrame - 1.0f;
}

/* 8C07CC64: moves a motion's frame on by a step. flags 2: backwards; 1: round and round, else it stops at
   the end, and 1 is returned */
Sint32 motion_step(Uint8 flags, Uint32 id, Sint32 n, Float *frame, Float step)
{
    Sint32 end = 0;
    Float last, f;

    if (flags & 2) step = -step;
    last = motion_last(id, n);
    f = *frame + step;
    if (step >= 0.0f) {
        if (f >= last) {
            if (flags & 1) {
                f -= last;
            } else {
                f = last;
                end = 1;
            }
        }
    } else {
        if (f < 0.0f) {
            if (flags & 1) {
                f += last;
            } else {
                f = 0.0f;
                end = 1;
            }
        }
    }
    *frame = f;
    return end;
}
