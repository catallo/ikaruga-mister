/* trail_shot.c: a shot that trails puffs (match/include/trail_shot.h). It starts at its scale, turns toward the ship
   it follows (aim_turn, its speed up then down), flies on its heading leaving shrinking puffs, and when a touch
   takes it (the hit object's flag: power_add, a puff, the ship's hit values) or its hit points are gone it fades
   out and ends. */
#include "sdk.h"
#include "task.h"
#include "camera.h"
#include "sprite.h"
#include "collide.h"
#include "aim.h"
#include "shot.h"
#include "ikmath.h"
#include "puff_fx.h"
#include "trail_shot.h"

extern void player_hit_set(Uint8 pl, Float a, Float b);                      /* 8C0884A8 */
extern Float rand_f(void);                                                  /* 8C07954C: -1 to 1 */
extern void sprite_draw_here(Uint32 flags, Uint32 id, NJS_POINT2 *scale, Angle ang);
extern void sprite_draw_here_z(Float z, Uint32 flags, Uint32 id, NJS_POINT2 *scale, Angle ang);
extern void hit_list_add(Sint32 side, HitObj *o);
extern void obj_init(HitObj *o, Uint32 team, Uint32 hp, Uint32 power, HitPart *parts1, HitPart *parts2);   /* 8C08A394 */
extern HitPart DAT_8c0e70f4[];       /* 8C0E70F4: a trail shot's hit parts (both of obj_init's lists, on the stack) */
extern Uint32 rand16(void);                                                  /* 8C079530 */
extern void power_add(Uint8 pl, Uint8 n);                                    /* 8C082D78 */
extern Sint32 g_frame_run;                                                   /* 8C174E04 */
extern void *DAT_8c1e7e88[2];                                                /* 8C1E7E88: the ships' works (ships_q) */
extern Uint8 stage_state_q[];                                                /* 8C1E7D24: the stage's state (flags at +0x2C) */

/* 8C09CF8C: a trail shot's update. Off the field (32.5 by 42.5) it ends. Else: while not fading, a hit (its flag)
   takes power and makes a puff, and its ship's place is followed (5% a frame); a stage flag fades it (state 2). State
   0 slows the scale to the target and then it turns (state 1: aim_turn toward the ship, the scale to 1 or 0.75 by
   the angle to the ship). State 2 shrinks its colour and scale, and ends when they are low. While it flies it moves
   on its heading and leaves a shrinking puff; its scale is set with a random bit. */
void trail_shot_update(void *work)
{
    TrailShot *s = work;
    NJS_POINT3 out;
    Float f;
    Sint32 target, d;
    Uint8 pl;

    if (s->pos.x < -32.5f || 32.5f < s->pos.x || s->pos.y < -42.5f || 42.5f < s->pos.y) {
        task_end(s);
        return;
    }
    if (s->state < 2) {
        if ((stage_state_q[0x2C] & 2) == 0) {
            if (s->hit.flag == 0) {
                s->sprite = 0x10900;
            } else {
                pl = (s->hit.flag & 8) != 0;
                power_add(pl, 1);
                polar_point(s->scale_to * 0.5f, s->heading, &out);
                player_hit_set(pl, out.x, out.y);
                s->sprite = ((g_frame_run >> 1) & 3) + 0x10604;
                puff_grow_create((s->hit.team & 1) == 0, &s->pos);
                if (s->hit.hp == 0) {
                    s->state = 2;
                }
            }
            s->ship.x = *(Float *)((Uint8 *)DAT_8c1e7e88[s->player] + 0x60) * 0.05f + s->ship.x * 0.95f;
            s->ship.y = *(Float *)((Uint8 *)DAT_8c1e7e88[s->player] + 0x64) * 0.05f + s->ship.y * 0.95f;
            s->ship.z = *(Float *)((Uint8 *)DAT_8c1e7e88[s->player] + 0x68) * 0.05f + s->ship.z * 0.95f;
        } else {
            s->state = 2;
        }
    }
    if (s->state == 0) {
        if (s->scale_to <= 0.5f) {
            s->state = 1;
        } else {
            s->scale_to = s->scale_to - 0.05f;
        }
    } else if (s->state == 1) {
        if (s->count < 0x3C) {
            if (s->speed < 0x1C0) {
                s->speed = s->speed + 0xC;
            }
        } else if (0 < s->speed) {
            s->speed = s->speed - 0xC;
        }
        s->count = s->count + 1;
        f = atan2f(s->pos.x - s->ship.x, s->ship.y - s->pos.y);
        target = (Sint32)(f * 10430.4f);
        s->heading = aim_turn((Sint32)&s->pos, s->heading, s->speed, target);
        d = angle_diff(s->heading, (Uint16)target);
        if (d < 0) {
            d = -d;
        }
        if (d < 0x401) {
            f = 1.0f;
        } else {
            f = 0.75f;
        }
        if (s->scale_to <= f) {
            s->scale_to = s->scale_to + 0.005f;
            if (f < s->scale_to) {
                s->scale_to = f;
            }
        } else {
            s->scale_to = s->scale_to - 0.025f;
            if (s->scale_to < f) {
                s->scale_to = f;
            }
        }
    } else if (s->state == 2) {
        if (s->scale.x < 0.8f) {
            if (s->colour < 0x21) {
                task_end(s);
                return;
            }
            s->colour = s->colour - 0x20;
        }
        s->scale.x = s->scale.x - 0.05f;
        s->scale.y = s->scale.x;
        s->sprite = ((g_frame_run >> 1) & 3) + 0x10604;
    }
    if (s->state < 2) {
        polar_point(s->scale_to, s->heading, &s->step);
        s->pos.x = s->pos.x + s->step.x;
        s->pos.y = s->pos.y + s->step.y;
        s->draw_angle = -s->heading;
        if (s->life < 0xFA) {
            s->life = s->life + 5;
        }
        puff_shrink_create((s->hit.team & 1) == 0, s->life, &s->pos);
    }
    f = rand_f();
    s->scale2.x = s->scale.x * (f * 0.125f + 1.2f);
    s->scale2.y = s->scale2.x;
}

/* 8C09CEA4: a trail shot's draw: its sprite (the flags' bank by the team, its colour, at its place in front of the
   camera, angle draw_angle), and its second sprite (at the second scale, in the team's second flag and colour 0xB4
   when the team bit is set); then its hit object goes in list 4 */
void trail_shot_draw(void *work)
{
    TrailShot *s = work;
    Uint32 flags;

    njPushMatrixEx();
    flags = 0x21000002 | (((s->hit.team & 1) != 0) ? 0x870000 : 0x840000);
    njTranslate(0, s->pos.x, s->pos.y, s->pos.z - (Float)DAT_8c1e7e90->dist);
    ((Uint8 *)&draw_color_a)[3] = s->colour;
    sprite_draw_here_z(1.0003f, flags, s->sprite, &s->scale, s->draw_angle);
    if ((s->hit.team & 1) != 0) {
        flags = flags | 0x20000000;
        ((Uint8 *)&draw_color_a)[3] = 0xB4;
    }
    sprite_draw_here(flags, 0x10A02, &s->scale2, s->draw_angle);
    hit_list_add(4, &s->hit);
    njPopMatrixEx();
}

/* 8C09D374: makes a trail shot (task on list 4, work 0x94) at pos, its heading ang, its scale to scale; kind 0
   makes its hit object team 0x11, else 0x22 (hp 5, power 1); it follows the ship aim_player_index gives */
void trail_shot_create(Float scale, Uint8 kind, Float *pos, Sint32 ang)
{
    TrailShot *s;
    Uint32 team;
    Sint32 p;

    s = task_create(trail_shot_update, trail_shot_draw, 0x94, 4);
    if (s != 0) {
        s->pos.x = pos[0];
        s->pos.y = pos[1];
        s->pos.z = pos[2];
        s->scale_to = scale;
        s->heading = ang;
        s->state = 0;
        p = aim_player_index((Float *)&s->pos);
        s->player = (Uint8)p;
        s->ship.x = *(Float *)((Uint8 *)DAT_8c1e7e88[s->player] + 0x60);
        s->ship.y = *(Float *)((Uint8 *)DAT_8c1e7e88[s->player] + 0x64);
        s->ship.z = *(Float *)((Uint8 *)DAT_8c1e7e88[s->player] + 0x68);
        s->count = 0;
        s->colour = 0xFF;
        s->scale.x = 1.25f;
        s->scale.y = 1.25f;
        s->draw_angle = rand16();
        s->speed = 0;
        s->life = 0;
        if (kind == 0) {
            team = 0x11;
        } else {
            team = 0x22;
        }
        obj_init(&s->hit, team, 5, 1, DAT_8c0e70f4, DAT_8c0e70f4);
    }
}
