/* spin_fx.c: a sprite turning about its owner: it is made (spin_create) with a random turn, runs while its owner
   does and its life is above 0, grows to alpha 200 and draws itself (spin_draw) at the place its matrix and its
   turns give. spin_create_for picks the colour of a player's ship. */
#include "sdk.h"
#include "task.h"
#include "ikmath.h"
#include "player_update.h"
#include "beam_fx.h"
#include "spin_fx.h"

extern Float rand_f(void);                             /* 8C07954C: -1 to 1 */
extern Sint32 rand16(void);                            /* 8C079530 */

#ifndef __MWERKS__
extern int ika_in_draw __attribute__((weak));       /* the port's (host/lib.c): the matrices' answers are only drawn */
#endif

/* 8C08D6CC: a spin's update: ends with its owner, when its stop byte is set or its life runs out; else the life
   goes on, the alpha rises, the turn goes on and the place it is drawn at is found (translation_rot).
   In the port the matrix work is counted as drawing (ika_in_draw, as task_draw_list does): its one answer, pos, is
   read only by spin_draw, and the stack is as it was after, so the MiSTer may make it in plain floats. A stage 4
   stretch of beams had a third of its late frames' CPU in this routine's exact FTRV (measured 2026-12-02) */
void spin_update(void *work)
{
    Spin *s = work;
    Task *owner = (Task *)s->owner - 1;

    if (owner->dying != 0) {
        task_end(s);
        return;
    }
    if (s->stop != 0 && *s->stop != 0) {
        task_end(s);
        return;
    }
    if (s->life > 0.0f) {
        s->life = s->life + s->rate;
    } else {
        task_end(s);
        return;
    }
    if (s->grow < 200) {
        s->grow += 4;
    }
    s->az = s->az + s->daz;
#ifndef __MWERKS__
    if (&ika_in_draw != 0) ika_in_draw++;
#endif
    njPushMatrixEx();
    njSetMatrix(0, s->matrix);
    if ((s->flags & 1) != 0) {
        njRotateY(0, s->az);
        njRotateZ(0, s->ay);
        njRotateX(0, s->ax);
        njScale(0, s->life, s->life, s->life);
        njTranslate(0, 0.0f, s->offset, 0.0f);
    } else {
        njRotateZ(0, s->az);
        njRotateY(0, s->ay);
        njRotateX(0, s->ax);
        njScale(0, s->life, s->life, s->life);
        njTranslate(0, 0.0f, 0.0f, s->offset);
    }
    translation_rot(&s->pos);
    njPopMatrixEx();
#ifndef __MWERKS__
    if (&ika_in_draw != 0) ika_in_draw--;
#endif
}

/* 8C08D804: makes a spin (task spin_update/spin_draw, work 0x40, list 4) for owner, drawn in matrix; its rate and
   scale have a little chance in them */
Spin *spin_create(Sint32 flags, Float offset, Float decay, Float scale, void *owner, Uint8 *stop, void *matrix,
                  Sint32 ax, Sint32 ay)
{
    Spin *s;

    s = task_create(spin_update, spin_draw, 0x40, 4);
    if (s != 0) {
        s->flags = flags;
        s->owner = owner;
        s->stop = stop;
        s->grow = 0;
        s->ax = ax;
        s->ay = ay;
        s->life = 1.0f;
        s->offset = offset;
        s->rate = rand_f() * 0.005f - decay;
        s->az = rand16();
        s->daz = (rand16() & 0xFF) - 0x80;
        s->matrix = matrix;
        scale = scale * 0.25f * rand_f() * 0.005f + scale;
        s->scale_b = scale;
        s->scale_a = scale;
    }
    return s;
}

/* 8C08D8D0: a spin whose flags have 2 added for the player whose ship has side 1 (the second colour) */
void spin_create_for(Uint8 player, Float offset, Float decay, Float scale, void *owner, Uint8 *stop,
                     void *matrix, Sint32 ax, Sint32 ay)
{
    Sint32 flags = 4;

    if (ships_q[player]->side != 0) {
        flags = 6;
    }
    spin_create(flags, offset, decay, scale, owner, stop, matrix, ax, ay);
}
