/* drop_part.c: a falling drop (family C part). Made at the top of the field with a speed down of 0.5: it goes on for 21
   frames, holds still for its hold count, then falls, faster each frame down to its top speed; when the area under it
   takes it (area_probe), it bounces up with a burst of sparks and a sound, and ends. */
#include "sdk.h"
#include "part.h"
#include "area.h"
#include "kill_burst.h"
#include "sound.h"
#include "drop_part.h"

/* 8C0ADCCC: a drop's step. State 0: 21 frames going down at its speed, then the speed is cleared; state 1: hold
   still for its hold count; state 2: the fall speeds up by accel a frame down to the top speed. It moves by its
   speed; if the area takes it, it bounces (its speed flips), sparks and a sound, and it ends (1). Once it has
   started (state not 0) and is out of view (culled not 0) it ends. */
Sint32 drop_step(void *work)
{
    PartC *c = work;
    DropFx *x = c->extra;

    if (c->unk_68 != 0) {
        if (c->p.culled != 0) {
            return 1;
        }
    }
    if (c->unk_68 == 0) {
        Uint16 n = x->count;

        x->count = n + 1;
        if (n > 20) {
            c->unk_68 = c->unk_68 + 1;
            x->count = 0;
            c->p.vel.x = 0.0f;
            c->p.vel.y = 0.0f;
        }
    } else if (c->unk_68 == 1) {
        Uint16 n = x->count;

        x->count = n + 1;
        if (x->hold < n) {
            c->unk_68 = c->unk_68 + 1;
        }
    } else if (c->unk_68 == 2) {
        if (x->max < c->p.vel.y) {
            c->p.vel.y = c->p.vel.y + x->accel;
        }
    }
    c->p.pos.x = c->p.pos.x + c->p.vel.x;
    c->p.pos.y = c->p.pos.y + c->p.vel.y;
    if (area_probe((Float *)&c->p.pos) == 0) {
        return 0;
    }
    c->p.vel.y = -c->p.vel.y;
    kill_burst(1.75f, 0xC2, &c->p.pos, &c->p.vel, 0x3FFF);
    snd_shot_play(&c->p.pos, 0x102);
    return 1;
}

/* 8C0ADDEC: makes a drop (part_c_make, extra 12) from src: its speed (0, -0.5, 0), its state 0, its extra: count 0,
   hold, max, accel. Returns it, or 0 when there is no room */
PartC *drop_make(Sint32 *src, Float max, Float accel, Sint16 hold)
{
    PartC *c = part_c_make(src, 12);

    if (c != 0) {
        DropFx *x;

        c->p.vel.x = 0.0f;
        c->p.vel.y = -0.5f;
        c->p.vel.z = 0.0f;
        c->step = drop_step;
        x = c->extra;
        x->count = 0;
        x->max = max;
        x->accel = accel;
        x->hold = hold;
    }
    return c;
}

/* 8C0ADE54: a drop of the usual kind (top speed -1.25, accel -0.05, no hold) at src */
PartC *drop_fall(Sint32 *src)
{
    return drop_make(src, -1.25f, -0.05f, 0);
}
