/* spark.c: the sparks: a task on list 4 (work 0x2C) that moves on at its speed, slowing by 5% a frame, and
   fades by its fade rate, to an end; its draw is a sprite at its place, scaled by its life */
#include "sdk.h"
#include "task.h"
#include "sprite.h"
#include "camera.h"
#include "ikmath.h"
#include "spark.h"

extern Float rand_f(void);                             /* 8C07954C: -1 to 1 */

/* 8C08C040: a spark's update: while its life is more than its fade, it goes on (its place by its speed, the speed
   down by 5%) and fades; else it ends */
void spark_update(void *work)
{
    Spark *s = work;

    if (s->fade < s->life) {
        s->life = s->life - s->fade;
        s->shown = s->life;
        s->pos.x = s->pos.x + s->vel.x;
        s->pos.y = s->pos.y + s->vel.y;
        s->pos.z = s->pos.z + s->vel.z;
        s->vel.x = s->vel.x * 0.95f;
        s->vel.y = s->vel.y * 0.95f;
        s->vel.z = s->vel.z * 0.95f;
    } else {
        task_end(s);
    }
}

/* 8C08BFC0: a spark's draw: its sprite at its place (in front of the camera), scaled by its life; it ends when it
   is off the screen */
void spark_draw(void *work)
{
    Spark *s = work;
    NJS_POINT2 screen;

    njPushMatrixEx();
    njTranslate(0, s->pos.x, s->pos.y, s->pos.z - (Float)DAT_8c1e7e90->dist);
    if (translation_screen(&screen) == 0) {
        sprite_draw_here(s->colour, s->sprite, (NJS_POINT2 *)&s->life, 0);
    } else {
        task_end(s);
    }
    njPopMatrixEx();
}

/* 8C08C0BC: makes a spark (task on list 4, work 0x2C) at pos, its speed (speed) in the direction angle, its life */
void spark_create(Uint32 flags, Uint32 colour, NJS_POINT3 *pos, Sint32 angle, Float speed, Float life)
{
    Spark *s;

    s = task_create(spark_update, spark_draw, 0x2C, 4);
    if (s != 0) {
        s->colour = colour;
        s->sprite = flags;
        s->pos = *pos;
        polar_point(speed, angle, &s->vel);
        s->life = life;
        s->shown = life;
        s->fade = rand_f() * 0.0075f + 0.01f;
    }
}
