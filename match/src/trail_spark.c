/* trail_spark.c: the trailing sparks. A trail task (trail_task_make, from a 0x40-byte spec) makes sparks every 8 frames
   for a count of times: one at its place, or, when its frame counter has bit 8 set, two (to either side of it, by the sign
   of its speed x). Each spark is a family A part (trail_spark_make) whose step (trail_spark_step) speeds it up by its
   two extra floats, moves it and turns it, and ends once it is low and culled. */
#include "sdk.h"
#include "task.h"
#include "part.h"
#include "trail_spark.h"

/* 8C0BFBD8: a trail spark's step: its speed gains its extra's two floats; it moves by its speed; its rot_y is 0x8000 less
   4096 times its speed x, its rot_z 4096 times its speed x. Ends (returns 1) when its height is under 30 and it is culled */
Sint32 trail_spark_step(void *work)
{
    PartA *s = work;
    Float *ex = s->extra;

    if (30.0f > s->p.pos.y && s->p.culled != 0) {
        return 1;
    }
    s->p.vel.x = s->p.vel.x + ex[0];
    s->p.vel.y = s->p.vel.y + ex[1];
    s->p.pos.x = s->p.pos.x + s->p.vel.x;
    s->p.pos.y = s->p.pos.y + s->p.vel.y;
    s->p.rot_y = (Angle)(32768.0f - s->p.vel.x * 4096.0f);
    s->p.rot_z = (Angle)(s->p.vel.x * 4096.0f);
    return 0;
}

/* 8C0BFC58: makes a trail spark (part_a_make, room 8) from the spec (the trail task's work): its place x and y, its speed
   x and y, its speed z 0, its step trail_spark_step and its extra the spec's floats at +0x20 and +0x24. Returns it or 0 */
PartA *trail_spark_make(TrailTask *spec)
{
    PartA *s;
    Float *ex;

    s = part_a_make((Sint32 *)spec, 8);
    if (s != 0) {
        s->p.vel.x = spec->speed_x;
        s->p.vel.y = spec->speed_y;
        s->p.vel.z = 0.0f;
        s->step = trail_spark_step;
        ex = s->extra;
        ex[0] = spec->side_a;
        ex[1] = spec->side_b;
    }
    return s;
}

/* 8C0BFCB8: the trail task's update: its frame counter goes up a frame. Every 8 frames: when the counter has no bit 8
   yet (after the count), one spark at its place; else two, at its place to one side (x 7.5 out, y 1.25 down) and to the
   other (x 7.5 back, y 2.5 up), the side by the sign of its speed x; then its place is put back. Its left count goes down
   and at 0 the task ends */
void trail_task_update(void *work)
{
    TrailTask *tk = work;
    Uint16 n;
    Float x;
    Float y;

    n = tk->frame;
    tk->frame = n + 1;
    if ((n & 7) == 0) {
        if ((tk->frame & 8) == 0) {
            trail_spark_make(tk);
        } else {
            x = tk->x;
            y = tk->y;
            if (0.0f <= tk->speed_x) {
                tk->x = x + 7.5f;
                tk->y = y - 1.25f;
            } else {
                tk->x = x - 7.5f;
                tk->y = y - 1.25f;
            }
            trail_spark_make(tk);
            if (0.0f <= tk->speed_x) {
                tk->x = x - 7.5f;
                tk->y = y + 2.5f;
            } else {
                tk->x = x + 7.5f;
                tk->y = y + 2.5f;
            }
            trail_spark_make(tk);
            tk->x = x;
            tk->y = y;
        }
        tk->left = tk->left - 1;
        if (tk->left == 0) {
            task_end(tk);
        }
    }
}

/* 8C0BFDB0: makes a trail task (trail_task_update, list 3, work 0x44): its work is a copy of the spec's 0x40 bytes, its
   frame counter 0 and its left count the spec's byte +0x3F. Returns 0 */
Sint32 trail_task_make(TrailTask *spec)
{
    TrailTask *tk;
    Uint32 *d;
    Uint32 *s;
    Sint32 i;

    tk = task_create(trail_task_update, 0, 0x44, 3);
    if (tk != 0) {
        d = (Uint32 *)tk;
        s = (Uint32 *)spec;
        for (i = 0; i < 16; i++) {
            d[i] = s[i];
        }
        tk->frame = 0;
        tk->left = spec->count;
    }
    return 0;
}
