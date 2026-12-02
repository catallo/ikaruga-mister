/* scatter.c: the scattered pieces of stage 1 (scatter_create; task scatter_update and scatter_draw on list 0, work
   0x28; up to 42 at once): a piece waits while the global DAT_8c1e7d68 is set, then flies for its time, then
   turns to one side (by where it is) and drifts across, ending when it is low on the field. */
#include "sdk.h"
#include "task.h"
#include "camera.h"
#include "model.h"
#include "motion.h"
#include "scatter.h"
#include "game.h"

extern Float DAT_8c1e7d68;              /* 8C1E7D68: while it is 0 the pieces start (set by the stage's script) */

/* 8C09555C: a piece's update: waits, then flies up for its timer and sets its drift by its x; drifting moves it
   and turns it; it ends in the drift once it is above -120 with its motion ended. The place's z gets its speed
   each frame, and the motion steps */
void scatter_update(void *work)
{
    Scatter *s = work;
    Uint16 n;

    if (U8(s->state) == 0) {
        if (DAT_8c1e7d68 == 0.0f) {
            s->state = s->state + 1;
        }
    } else if (U8(s->state) == 1) {
        n = s->count;
        s->count = n + 1;
        if (s->timer < n) {
            if (s->pos.x <= 115.0f) {
                s->motion = 1;
            } else {
                s->motion = 2;
            }
            s->mflags = 0;
            s->frame = 0.0f;
            s->state = s->state + 1;
        }
    } else if (U8(s->state) == 2) {
        if (-120.0f < s->pos.y && U8(s->done) != 0) {
            task_end(s);
            return;
        }
        s->pos.y = s->pos.y + 0.25f;
        if (U8(s->dir) == 0) {
            s->vy = s->vy + 0.025f;
        } else {
            s->vy = s->vy - 0.025f;
        }
        if (s->pos.x <= 115.0f) {
            s->vx = s->vx + 0.025f;
        } else {
            s->vx = s->vx - 0.025f;
        }
        s->angle = (Sint32)(s->vx * 2048.0f);
        s->pos.x = s->pos.x + s->vx;
    }
    s->pos.z = s->pos.z + s->vy;
    motion_step(s->mflags, 0x30000, s->motion, &s->frame, 1.0f);
}

/* 8C0954DC: a piece's draw: its model at its place, turned about y and by its angle about z; the motion at its
   frame, its result kept as done; the other way when side is set */
void scatter_draw(void *work)
{
    Scatter *s = work;
    Uint32 flags = 0x48000000;

    if (U8(s->side) != 0) {
        flags = 0x48010000;
    }
    njPushMatrixEx();
    njTranslateEx(&s->pos);
    njRotateY(0, 0x8000);
    njRotateZ(0, s->angle);
    s->done = model_draw_motion(s->frame, flags, 0x30000, s->motion);
    njPopMatrixEx();
}

/* 8C0956B4: makes a piece (task scatter_update, scatter_draw, work 0x28, list 0) from a record: its place (z 30
   more), its timer (the record's byte at +0x39 << 5), its side and direction bytes, its speed (-0.05 in y, 0 in x) */
Scatter *scatter_create(void *rec)
{
    Scatter *s;
    Uint8 *r = rec;

    s = task_create(scatter_update, scatter_draw, 0x28, 0);
    if (s != 0) {
        s->pos.x = ((Float *)r)[0];
        s->pos.y = ((Float *)r)[1];
        s->pos.z = ((Float *)r)[2];
        s->pos.z = s->pos.z + 30.0f;
        s->vy = -0.05f;
        s->vx = 0.0f;
        s->done = 0;
        s->side = r[0x38];
        s->count = 0;
        s->state = 0;
        s->timer = (Uint16)(r[0x39] << 5);
        s->dir = r[0x3A];
        s->frame = 0.0f;
        s->mflags = 1;
        s->motion = 0;
        s->angle = 0;
    }
    return s;
}
