/* seeker.c: the homing orb: a task on list 4 (seeker_create) that starts at one speed, turns toward the nearer ship (its
   turn rate growing for its first 75 frames, then shrinking) and speeds up when it heads at it. The ship's touch makes
   the player a bullet absorbed (power_add), a halo, and the orb fades. */
#include "sdk.h"
#include "task.h"
#include "object.h"
#include "sprite.h"
#include "ikmath.h"
#include "player_update.h"
#include "burst_fx.h"
#include "seeker.h"

extern Sint32 g_frame_run;                           /* 8C174E04 */
extern Uint8 DAT_8c1e7d50;                           /* 8C1E7D50: a stage flag (bit 1: orbs end) */
extern Uint32 rand16(void);                          /* 8C079530 */
extern Float rand_f(void);                           /* 8C07954C */
extern Sint32 angle_diff(Uint32 a, Uint16 b);        /* 8C088B00 */
extern void power_add(Uint8 pl, Uint8 n);            /* 8C082D78 */
extern void hit_list_add(Sint32 side, HitObj *o);    /* 8C08A5E4 */
extern Sint32 FUN_8c094630(NJS_POINT3 *p, Sint32 cur, Sint32 step, Sint32 target);   /* 8C094630: cur turned toward target by at most step */
extern Sint32 FUN_8c094524(NJS_POINT3 *p);           /* 8C094524: the ship nearer p (0 or 1) */
extern HitPart DAT_8c0e081c[];                       /* 8C0E081C: the orb's hit parts */

/* 8C091A24: a seeker's draw: its sprite at its place (z 1.0003 or 1.0004 by its colour) and, in the colour with bit 0, a
   glowing one under; in the other colour the first sprite also drawn smaller as 0x10900; its hit object in list 4 */
void seeker_draw(void *work)
{
    Seeker *s = work;
    Uint32 flags;
    NJS_POINT2 sc;

    njPushMatrixEx();
    if ((s->hit.team & 1) == 0) {
        flags = 0x21840002;
    } else {
        flags = 0x21870002;
    }
    njTranslate(0, s->pos.x, s->pos.y, s->pos.z - (Float)DAT_8c1e7e90->dist);
    ((Uint8 *)&draw_color_a)[3] = s->alpha;
    sprite_draw_here_z((s->hit.team & 1) == 0 ? 1.0003f : 1.0004f, flags, s->sprite, (NJS_POINT2 *)s->scale,
                       -s->angle_draw);
    if ((s->hit.team & 1) == 0) {
        if (s->sprite == 0x10900) {
            sc.x = s->scale[0] * 0.85f;
            sc.y = s->scale[1] * 0.85f;
            sprite_draw_here_z(1.0004f, 0x20810002, s->sprite, &sc, -s->angle_draw);
        }
    } else {
        flags = 0x20870002;
        ((Uint8 *)&draw_color_a)[3] = 0xB4;
    }
    sprite_draw_here(flags, 0x10A02, (NJS_POINT2 *)s->glow, s->angle_draw);
    hit_list_add(4, &s->hit);
    njPopMatrixEx();
}

/* 8C091B84: a seeker's update: it ends outside the field; touched (hit flags) it gives its ship's player the absorb
   (power_add, player_hit_set), makes a halo and fades; each frame it follows the ship's place, turns toward it at its
   turn rate, speeds toward its speed for the turn, and flies, leaving puffs and flickering */
void seeker_update(void *work)
{
    Seeker *s = work;
    Sint32 d, t, step;
    Float lim;
    Uint8 side;
    NJS_POINT3 v;

    if (s->pos.x < -32.5f || 32.5f < s->pos.x || s->pos.y < -42.5f || 42.5f < s->pos.y) {
        task_end(s);
        return;
    }
    if (s->state < 2) {
        if ((DAT_8c1e7d50 & 2) != 0) {
            s->state = 2;
        } else {
            if (s->hit.flag != 0) {
                side = (s->hit.flag & 8) != 0;
                power_add(side, 1);
                polar_point(s->speed * 0.5f, s->angle, &v);
                player_hit_set(side, v.x, v.y);
                s->sprite = ((g_frame_run >> 1) & 3) + 0x10604;
                halo_create((s->hit.team & 1) == 0, &s->pos);
                if (s->hit.hp == 0) {
                    s->state = 2;
                }
            } else {
                s->sprite = 0x10900;
            }
            s->ship_pos[0] = s->ship_pos[0] * 0.95f + ships_q[s->ship]->pos[0] * 0.05f;
            s->ship_pos[1] = s->ship_pos[1] * 0.95f + ships_q[s->ship]->pos[1] * 0.05f;
            s->ship_pos[2] = s->ship_pos[2] * 0.95f + ships_q[s->ship]->pos[2] * 0.05f;
        }
    }
    if (s->state == 0) {
        if (s->speed > s->speed_lo) {
            s->speed = s->speed - 0.05f;
        } else {
            s->state = 1;
        }
    } else if (s->state == 1) {
        if (s->age++ < 75) {
            if (s->turn < s->turn_max) {
                s->turn = s->turn + 0x20;
            }
        } else if (s->turn > 0) {
            s->turn = s->turn - 0x10;
        }
        t = (Sint32)(atan2f(-(s->ship_pos[0] - s->pos.x), s->ship_pos[1] - s->pos.y) * 10430.381f);
        d = angle_diff(s->angle, FUN_8c094630(&s->pos, s->angle, s->turn, t));
        step = d < 0 ? -d : d;
        step = step >> 1;
        if (d >= 0) {
            step = -step;
        }
        s->angle = s->angle + step;
        d = angle_diff(s->angle, t);
        if ((d < 0 ? -d : d) > 0x400) {
            lim = s->speed_lo;
        } else {
            lim = s->speed_hi;
        }
        if (s->speed > lim) {
            s->speed = s->speed - 0.025f;
            if (s->speed < lim) {
                s->speed = lim;
            }
        } else {
            s->speed = s->speed + 0.00325f;
            if (s->speed > lim) {
                s->speed = lim;
            }
        }
    } else if (s->state == 2) {
        if (s->scale[0] < 0.8f) {
            if (s->alpha > 0x20) {
                s->alpha = s->alpha - 0x20;
            } else {
                task_end(s);
                return;
            }
        }
        s->scale[0] = s->scale[0] - 0.05f;
        s->scale[1] = s->scale[0];
        s->sprite = ((g_frame_run >> 1) & 3) + 0x10604;
    }
    if (s->state < 2) {
        polar_point(s->speed, s->angle, &s->step);
        s->pos.x = s->pos.x + s->step.x;
        s->pos.y = s->pos.y + s->step.y;
        s->angle_draw = -s->angle;
        if (s->trail < 0xFA) {
            s->trail = s->trail + 5;
        }
        puff_create((s->hit.team & 1) == 0, s->trail, &s->pos);
        s->scale[0] = s->scale[1] = rand_f() * 0.25f + 1.25f;
    }
    s->glow[0] = s->glow[1] = s->scale[0] * (rand_f() * 0.125f + 1.2f);
}

/* 8C091FB8: makes a seeker at pos (task seeker_update, seeker_draw, work 0xA0, list 4): its low and high speeds, its speed,
   the colour (alt 0: team 0x11, else 0x22), its turn rate limit and its heading; it chases the nearer ship */
void seeker_create(Float speed_lo, Float speed_hi, Float speed, Uint8 alt, NJS_POINT3 *pos, Sint32 turn_max, Sint32 angle)
{
    Seeker *s;

    s = task_create(seeker_update, seeker_draw, 0xA0, 4);
    if (s != 0) {
        s->pos = *pos;
        s->speed_lo = speed_lo;
        s->speed_hi = speed_hi;
        s->speed = speed;
        s->angle = angle;
        s->state = 0;
        s->ship = FUN_8c094524(&s->pos);
        s->ship_pos[0] = ships_q[s->ship]->pos[0];
        s->ship_pos[1] = ships_q[s->ship]->pos[1];
        s->ship_pos[2] = ships_q[s->ship]->pos[2];
        s->age = 0;
        s->alpha = 0xFF;
        s->scale[1] = 1.25f;
        s->scale[0] = 1.25f;
        s->angle_draw = rand16();
        s->turn_max = turn_max;
        s->turn = 0;
        s->trail = 100;
        obj_init(&s->hit, alt == 0 ? 0x11 : 0x22, 5, 1, DAT_8c0e081c, DAT_8c0e081c);
    }
}

/* 8C0920F0: seeker_create with speeds 0.625 and 0.925 and turn limit 0x400 */
void seeker_create_a(Float speed, Uint8 alt, NJS_POINT3 *pos, Sint32 angle)
{
    seeker_create(0.625f, 0.925f, speed, alt, pos, 0x400, angle);
}
