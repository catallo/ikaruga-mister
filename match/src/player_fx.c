/* player_fx.c: the effects of the player's ship and shot: a hit effect (a rising sprite, task on list 4), the
   hit sparks (sparks_burst_q, the spark file's), the ship's burst when it goes, and the two ships' hit values. */
#include "sdk.h"
#include "ikmath.h"
#include "game.h"
#include "sprite.h"
#include "spark.h"
#include "task.h"
#include "script.h"
#include "player_update.h"

Sint32 rand16(void);                                    /* 8C079530 */
extern Float rand_f(void);                              /* 8C07954C */

/* 8C08C168: n sparks (spark_create) at pos in random directions: the first two arguments are the kind (its low byte
   makes the colour, with 0x5800000) and the place; the angle is base plus the mask's bits of a random number, less
   half the mask; the speed is s0 plus s1 times a random number (-1 to 1), the life s2 plus s3 times another */
void sparks_burst_q(Sint32 kind, Float *pos, Sint32 base, Uint32 mask, Float s0, Float s1, Float s2, Float s3,
                    Uint8 n)
{
    Uint8 i;

    for (i = 0; i < n; i++) {
        Float r1 = rand_f();
        Sint32 r = rand16();
        Float r2 = rand_f();

        spark_create(0x10A02, ((Uint32)(Uint8)kind << 16) | 0x5800000, (NJS_POINT3 *)pos,
                     ((mask & r) + base) - ((Sint32)mask >> 1), s0 + s1 * r1, s2 + s3 * r2);
    }
}
void FUN_8c08bcac(void *p, Float *v, Sint32 n, Float a, Float b, Float c);  /* 8C08BCAC: a ring of bullets (bullet_ring_a) */
void FUN_8c08be38(void *p, Float *v, Sint32 n, Float a, Float size);      /* 8C08BE38: a burst (bullet_burst_b) */
extern Uint32 DAT_8c0e02f4[3];                          /* the burst's vector (8C0E02F4, constant data) */
extern Player *ships_q[2];                          /* the ships' work, by player (player_update.c) */

/* 8C088520: the hit effect's update (list 4): the frame counts; the first two frames rise by its rise a frame, and
   the sprite goes on to its next one at the second; from the third, the task ends */
void hit_fx_update(FxWork *w)
{
    Uint8 s = w->state;

    w->state = s + 1;
    if ((Uint8)(s + 1) < 3) {
        w->pos[1] = w->pos[1] + w->rise;
        if (w->state == 2)
            w->sprite = w->sprite + 1;
    } else {
        task_end(w);
    }
}

/* 8C0884C0: the hit effect's draw: its sprite at its place (the camera's depth taken off its z), at the current
   matrix */
void hit_fx_draw(FxWork *w)
{
    njPushMatrixEx();
    njTranslate(0, w->pos[0], w->pos[1], w->pos[2] - (Float)DAT_8c1e7e90->dist);
    sprite_draw_here_z(1.0f, w->flags, w->sprite, (NJS_POINT2 *)w->scale, 0);
    njPopMatrixEx();
}

/* 8C088564: a hit effect (task on list 4, work 0x24) at pos. kind's bit 0 picks the side (the flags' bit 0x40000
   or 0x10000 and so on); big 0: a small one (rises 1.5 a frame); else a larger one with the blend bit 0x1000000,
   scale 1.25, or 2.0 when more */
void hit_fx_create(Uint32 kind, Float *pos, Sint8 big, Sint8 more)
{
    FxWork *w = task_create((void (*)(void *))hit_fx_update, (void (*)(void *))hit_fx_draw, 0x24, 4);
    Uint32 f = 0;

    if (w != 0) {
        w->state = 0;
        w->pos[0] = pos[0];
        w->pos[1] = pos[1];
        w->pos[2] = pos[2];
        if (big == 0) {
            if ((kind & 1) == 0)
                f = 0x810000;
            w->flags = f;
            w->sprite = 0x10B02;
            w->scale[0] = 1.0f;
            w->scale[1] = 1.0f;
            w->rise = 1.5f;
        } else {
            if ((kind & 1) == 0)
                f = 0x840000;
            w->flags = f | 0x1000000;
            w->sprite = 0x10B00;
            if (more == 0) {
                w->scale[0] = 1.25f;
                w->scale[1] = 1.25f;
            } else {
                w->scale[0] = 2.0f;
                w->scale[1] = 2.0f;
            }
            w->rise = 2.0f;
        }
    }
}

/* 8C0880C0: the hit sparks' update (task on list 4, work 0x18): sparks at its place while the timer is over 2.5;
   the timer goes down by 0.125 a frame above 1.5; below it, the life counts down by 0x30 while it is over 0x30,
   else the task ends. On odd frames the random number is renewed */
void hit_spark_update(SparkWork *w)
{
    if (w->timer > 2.5f)
        sparks_burst_q(4, w->pos, 0, 0xFFFF, 1.2f, 0.75f, 0.175f, 0.025f, 4);
    if (w->timer <= 1.5f) {
        if (w->life < 0x31) {
            task_end(w);
            return;
        }
        w->life = w->life - 0x30;
    } else {
        w->timer = w->timer - 0.125f;
    }
    if ((g_frame_run & 1) != 0)
        w->rnd = rand16();
}

/* 8C08802C: the hit sparks' draw: the sprite at its place, its scale the timer's double, its colour's alpha the
   life; its angle the random number */
void hit_spark_draw(SparkWork *w)
{
    Float sc[2];

    njPushMatrixEx();
    njTranslate(0, w->pos[0], w->pos[1], w->pos[2] - (Float)DAT_8c1e7e90->dist);
    sc[0] = w->timer * 2.0f;
    sc[1] = sc[0];
    ((Uint8 *)&draw_color_a)[3] = w->life;
    sprite_draw_here_z(1.0f, 0x21840000, 0x10A02, (NJS_POINT2 *)sc, w->rnd);
    njPopMatrixEx();
}

/* 8C088178: a ship's hit sparks (task on list 4, work 0x18) at the ship pl's place, and a burst of 50 sparks there */
void hit_spark_create(Uint32 pl)
{
    SparkWork *w = task_create((void (*)(void *))hit_spark_update,
                                   (void (*)(void *))hit_spark_draw, 0x18, 4);
    Player *s = ships_q[pl & 0xFF];

    if (w != 0) {
        w->pos[0] = s->pos[0];
        w->pos[1] = s->pos[1];
        w->pos[2] = s->pos[2];
        w->timer = 5.0f;
        w->life = 0xFF;
        w->rnd = rand16();
    }
    sparks_burst_q(4, w->pos, 0, 0xFFFF, 2.0f, 1.0f, 0.175f, 0.025f, 50);
}

/* 8C088228: the ship's burst when it goes: its effect set-up at its place, then the sparks of its player */
void ship_burst(Player *w)
{
    Uint32 v[3];

    v[0] = DAT_8c0e02f4[0];
    v[1] = DAT_8c0e02f4[1];
    v[2] = DAT_8c0e02f4[2];
    FUN_8c08bcac(w->pos, (Float *)v, 8, 2.0f, 0.5f, 0.4f);
    FUN_8c08be38(w->pos, (Float *)v, 8, 1.5f, 1.5f);
    hit_spark_create(w->pl);
}

/* 8C0884A8: the two hit values of ship pl (floats: the other ship's pair, from player_pair_q) */
void player_hit_set(Uint8 pl, Float a, Float b)
{
    ships_q[pl]->hit[0] = a;
    ships_q[pl]->hit[1] = b;
}
