/* fig8_spark.c: the sparks of the figure-eight controller (fig8_spark.h): made from a side's place, drawn with their sprites */
#include "sdk.h"
#include "model.h"
#include "object.h"
#include "sprite.h"
#include "collide.h"
#include "aim.h"
#include "camera.h"
#include "player.h"
#include "task.h"
#include "fig8_spark.h"

extern void FUN_8c0c9980(void *work);        /* 8C0C9980: the spark's update (not written here) */
extern Float rand_f(void);                   /* 8C07954C */
extern Sint32 model_draw(Uint32 flags, Uint32 id);   /* 8C07AB1C */
extern Player *ships_q[2];                   /* the two ships (player_update.c) */
extern Uint32 DAT_8c114690[];                /* the hit object's parts (the same for both bounds) */

/* 8C0C9D24: makes a spark (task of 0xA4 bytes, list 4, update 8C0C9980, draw fig8_spark_draw): its owner, its place
   (copied), its speed and size, the value for its draw's angle; its side (kind bits 7 and 0); the nearest ship, the
   ship's three floats; its sprites; its hit object (team 0x35 or 0x36 by the kind's bit 0) */
void fig8_spark_make(void *owner, Uint8 kind, Float *place, Sint32 value, Float speed, Float size)
{
    Fig8Spark *w = task_create(FUN_8c0c9980, fig8_spark_draw, 0xA4, 4);

    if (w != 0) {
        w->owner = owner;
        w->speed = speed;
        w->size = size;
        w->pos[0] = place[0];
        w->pos[1] = place[1];
        w->pos[2] = place[2];
        w->angle_y = value;
        w->half_speed = speed * 0.5f;
        w->side_bit = kind & 0x80;
        w->flip = kind & 1;
        w->unk_01 = 0;
        w->ship = aim_player_index(w->pos);
        w->from_ship[0] = *(Float *)((Uint8 *)ships_q[w->ship] + 0x60);
        w->from_ship[1] = *(Float *)((Uint8 *)ships_q[w->ship] + 0x64);
        w->from_ship[2] = *(Float *)((Uint8 *)ships_q[w->ship] + 0x68);
        w->from_ship[3] = 0.0f;
        w->timer = 0;
        w->flag_04 = 0;
        w->angle_z = 0;
        w->turn = 0;
        w->sprite_id = 0x10708;
        w->scale_x = 1.25f;
        w->scale_y = 1.25f;
        obj_init(&w->hit, (kind & 1) == 0 ? 0x35 : 0x36, 1, 1, (HitPart *)DAT_8c114690, (HitPart *)DAT_8c114690);
        w->hit.kind |= 2;
        w->sprite_flags = ((w->hit.team & 1) ? 7 : 4) << 16 | 0x1800000;
    }
}

/* 8C0C983C: a spark's draw: its matrix at its place (less the camera's distance), turned by its angles, its model;
   hit on the hit list; and when its flag is set, its two glow sprites */
void fig8_spark_draw(void *work)
{
    Fig8Spark *w = work;
    NJS_POINT2 p;
    NJS_POINT2 q;
    Uint32 flags;

    njPushMatrixEx();
    flags = w->flip ? 0x10000 : 0;
    njTranslate(0, w->pos[0], w->pos[1], w->pos[2] - (Float)DAT_8c1e7e90->dist);
    njRotateX(0, 0x4000);
    njRotateY(0, w->angle_y);
    njRotateZ(0, w->angle_z);
    model_draw(flags | 1, 0x30002);
    hit_list_add(3, &w->hit);
    if (w->flag_04 != 0) {
        p.x = w->scale * (rand_f() * 0.25f + 1.0f);
        p.y = p.x;
        sprite_draw_here_z(1.001f, w->sprite_flags, 0x10900, &p, w->angle_y);
        q.x = w->scale_x * w->scale;
        q.y = w->scale_y * w->scale;
        sprite_draw_here_z(1.001f, w->sprite_flags, w->sprite_id, &q, w->angle_y);
    }
    njPopMatrixEx();
}
