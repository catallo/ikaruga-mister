/* spark_rise.c: the rising sparks (spark_rise.h): a task (list 3, work 0x28) that is made at a place with a size and a kind.
   It rises (its scale down, its alpha up) in state 0, then spins and fades out in state 1 and ends. Its draw is two sprites
   at its place in front of the camera: the first at its scale, the second at its speed times 0.725 and its size. */
#include "sdk.h"
#include "task.h"
#include "sprite.h"
#include "camera.h"
#include "spark_rise.h"

extern Uint32 rand16(void);                         /* 8C079530 */

/* 8C0C281C: makes a spark at the place (three floats) with size fr4 and kind (0: flags 0x870000, else 0x840000); its scale
   2, its speed 1, its angle 0, its frame 0 */
void spark_rise_make(Float size, Uint8 kind, Float *at)
{
    SparkRise *s;

    s = (SparkRise *)task_create(spark_rise_step, spark_rise_draw, 0x28, 3);
    if (s != 0) {
        s->pos[0] = at[0];
        s->pos[1] = at[1];
        s->pos[2] = at[2];
        s->vy = 1.0f;
        s->scale = 2.0f;
        s->size = size;
        s->state = 0;
        s->alpha = 0;
        s->rnd = rand16();
        s->frame = 0;
        s->angle = 0;
        if (kind == 0) {
            s->flags = 0x870000;
        } else {
            s->flags = 0x840000;
        }
    }
}

/* 8C0C2748: a spark's update: in state 0 its scale goes down 0.0625 (to 0, not below) and its alpha up 8 until 0xF7, then
   it is 0xFF and state 1; in state 1 its alpha goes down 8, and while the angle is under 0x4000 it turns 0x200 and its speed
   is njCos of it; when the alpha is 8 or less it ends. Its frame count goes on, and every 4th frame its angle is rand16 */
void spark_rise_step(void *work)
{
    SparkRise *s = (SparkRise *)work;

    if (s->state == 0) {
        if (s->scale > 0.0f) {
            s->scale = s->scale - 0.0625f;
        }
        if (s->alpha < 0xF7) {
            s->alpha = s->alpha + 8;
        } else {
            s->alpha = 0xFF;
            s->state = s->state + 1;
        }
    } else if (s->state == 1) {
        if (s->alpha <= 8) {
            task_end(s);
            return;
        }
        s->alpha = s->alpha - 8;
        if (s->angle < 0x4000) {
            s->angle = s->angle + 0x200;
            s->vy = njCos(s->angle);
        }
    }
    s->frame = s->frame + 1;
    if ((s->frame & 3) == 0) {
        s->rnd = rand16();
    }
}

/* 8C0C265C: a spark's draw: with its matrix at its place (in front of the camera): if its scale is over 0, a sprite of its
   flags with id 0x10903 at its scale, alpha in draw_color_a's top byte; then a sprite 0x10904 at 1.001 depth, its scale being
   speed * 0.725 * size, at its rnd angle */
void spark_rise_draw(void *work)
{
    SparkRise *s = (SparkRise *)work;
    NJS_POINT2 sc;
    Float scale;

    njPushMatrixEx();
    njTranslate(0, s->pos[0], s->pos[1], s->pos[2] - (Float)DAT_8c1e7e90->dist);
    if (s->scale > 0.0f) {
        *((Uint8 *)&draw_color_a + 3) = s->alpha;
        sc.x = s->scale;
        sc.y = s->scale;
        sprite_draw_here(s->flags | 0x21000000, 0x10903, &sc, 0);
    }
    *((Uint8 *)&draw_color_a + 3) = s->alpha;
    scale = s->vy * 0.725f * s->size;
    sc.x = scale;
    sc.y = scale;
    sprite_draw_here_z(1.001f, s->flags | 0x21000000, 0x10904, &sc, s->rnd);
    njPopMatrixEx();
}
