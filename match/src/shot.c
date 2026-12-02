/* shot.c: the ship's shot: made by the player's code (shot_create_q), flown up the screen and ended when it
   leaves the field or hits something (shot_update_q), and the angle difference the hit code uses */
#include "sdk.h"
#include "task.h"
#include "script.h"
#include "sprite.h"
#include "player_update.h"
#include "shot.h"
#include "piece_fx.h"

extern Uint8 FUN_8c08b1e4(NJS_POINT3 *p);                  /* 8C08B1E4: a bit when p is in something (not named) */
extern void FUN_8c08a394(Uint16 *p, Uint8 flags, Uint16 a, Uint16 b, void *table, Sint32 c);
extern char DAT_8c0e03d8[], DAT_8c0e0378[], DAT_8c0e0418[];
extern Uint8 FUN_8c08ac44(NJS_POINT3 *pos, Sint32 bias);      /* 8C08AC44: the hit object nearest the point (0xFF none) */
extern Float *FUN_8c08ae30(Sint32 n);                         /* 8C08AE30: hit object n's place (x, y) */
extern Sint32 FUN_8c08af48(Sint32 n);                         /* 8C08AF48: hit object n is alive and can be hit */
extern Sint32 FUN_8c08af8c(Sint32 n);                         /* 8C08AF8C: hit object n is in use */
extern void FUN_8c08adb0(Sint32 n, Uint8 flags);              /* 8C08ADB0: hit object n is locked on (its count up) */
extern void FUN_8c08adf0(Sint32 n, Uint8 flags);              /* 8C08ADF0: the lock on it ends */
extern void FUN_8c08a5e4(Sint32 list, Uint16 *hit);           /* 8C08A5E4: puts a hit structure in a list to be checked */
extern void FUN_8c08c4f4(Uint32 flags, void *parent, NJS_POINT3 *pos, Float speed, Float size);   /* 8C08C4F4: piece_spawn (piece_fx.c)/* in the definition's order: on the SH-4 the floats travel apart, so the order did not show; natively it does */

/* 8C088B00: the difference of an angle and a 16-bit one, wrapped into -0x7FFF..0x7FFF */
Sint32 angle_diff(Uint32 a, Uint16 b)
{
    Sint32 d;

    d = (Uint16)a - b;
    for (; d > 0x7FFF; d -= 0x10000) {
    }
    for (; d < -0x7FFF; d += 0x10000) {
    }
    return d;
}

/* 8C088874: flies the shot up the field; a hit (a probe in something above it, flags[6] bit 3: its effect at
   once) ends it, or it ends when it leaves the field */
void shot_update_q(void *work)
{
    Shot *s = work;
    NJS_POINT3 q;
    NJS_POINT3 v;
    Uint32 kind;

    if (s->pos.x < -30.0f || s->pos.x > 30.0f || s->pos.y < -40.0f || s->pos.y > 40.0f) {
        task_end(s);
        return;
    }
    if (stage_state_q.flags[6] & 8) {
        kind = (s->draw_flags & 1) ? 7 : 4;
        v.x = s->vel.x * 0.5f;
        v.y = s->vel.y * 0.5f;
        v.z = s->vel.z * 0.5f;
        shot_hit_create(kind, &s->pos, &v, 0.5f, 20.0f);   /* the game leaves the 0.5 in fr4 from the products */
        task_end(s);
        return;
    }
    if (s->hit == 0) {
        q.x = s->pos.x;
        q.z = s->pos.z;
        q.y = s->pos.y + 2.0f;
        s->hit |= FUN_8c08b1e4(&q);
        q.y = s->pos.y + 1.0f;
        s->hit |= FUN_8c08b1e4(&q);
        q.y = s->pos.y;
        s->hit |= FUN_8c08b1e4(&q);
        q.y = s->pos.y - 1.0f;
        s->hit |= FUN_8c08b1e4(&q);
        if (s->hit != 0) {
            s->frames = 0;
        }
    } else {
        s->frames = 0;
        s->left--;
    }
    s->pos.y += s->vel.y;
    s->frames++;
}

/* 8C088A08: makes a shot (task 8C088874/8C088664, work 0x64, list 2): from the player's ship (player 1 gets flags
   bit 3), at pos, moving at vel; kind 0 is the plain shot, else the other one (its table of hit values) */
void shot_create_q(Sint32 player, Uint32 flags, NJS_POINT3 *pos, NJS_VECTOR *vel, Sint32 kind)
{
    Shot *s;

    s = task_create(shot_update_q, (void (*)(void *))shot_draw_q, 100, 2);
    if (s != 0) {
        s->player = player;
        s->frames = 0;
        if (player != 0) {
            flags |= 8;
        }
        s->pos = *pos;
        s->vel = *vel;
        s->kind = kind;
        if (kind == 0) {
            FUN_8c08a394(&s->hit_mode, flags, 1, 2, DAT_8c0e03d8, 0);
        } else {
            FUN_8c08a394(&s->hit_mode, flags, 1, 1, DAT_8c0e0378, 0);
        }
        s->hit_mode |= 0x41;
        s->hit = 0;
        s->left = 1;
    }
}

/* 8C088B48: the laser's draw: its hit structure is put in the list to be checked (while it flies and has a target);
   the ribbon, a strip of up to 32 corners made from pts, goes to the screen as a textured strip fading with life */
void laser_draw(void *work)
{
    Laser *w = work;
    NJS_POINT3 p;
    NJS_TEXTURE_VTX v[32];
    Sint32 n;
    Uint32 flags;
    Uint8 life;
    Float t;
    Uint8 i;

    if (w->state == 0 && (w->hit_state & 0x80) != 0) {
        w->state = 1;
    }
    njPushMatrixEx();
    njTranslate(0, w->pos.x, w->pos.y, w->pos.z - (Float)DAT_8c1e7e90->dist);
    if (w->state == 0 && w->target != 0xFF) {
        FUN_8c08a5e4(2, &w->hit_mode);
    }
    njPopMatrixEx();
    if (w->len >= 2) {
        flags = 0x1000000;
        flags |= (w->hit_flags & 2) == 0 ? 0x870000 : 0x840000;
        if (w->len < 16) {
            n = w->len << 1;
        } else {
            n = 32;
        }
        life = w->life;
        t = w->t0;
        for (i = 0; i < n; i++) {
            njCalcPointEx(&w->pts[1 + i], &p);
            njCalcScreen(&p, &v[i].x, &v[i].y);
            v[i].z = 1.0f;
            v[i].u = (i & 1) == 0 ? 0.0f : 0.5f;
            v[i].v = t;
            v[i].col = (Uint32)life << 24 | 0xFFFFFF;
            if ((i & 1) != 0) {
                t = w->dt + t;
            }
        }
        draw_blend(flags);
        sprite_tex(flags, 0x10C00);
        njDrawTexture2DExStart(1);
        njDrawTexture2DExSetData(v, n);
        njDrawTexture2DExEnd();
    }
}

/* 8C088D44: the laser's update. Flying (state 0): in the first 12 frames it moves with the ship and looks for a
   target (FUN_8c08ac44); later it turns towards the locked target (or the nearest one within 0x2000 of its
   heading), turning faster each frame (the turn speed up by 40, to 0x2000), flies at its speed (faster while it
   points at the target) and stops on the target if it can reach it. Ends (state 1) when it leaves the field with no
   target, hits (the hit structure's bit 7) or the stage says so (flags[6] bit 3); then the ribbon runs off its tail
   (state 2, life down by 16) and the task ends. The ribbon (the end of the routine) is rebuilt each frame: corners
   a unit either side of each ring entry, across the direction between neighbours */
void laser_update(void *work)
{
    Laser *w = work;
    Float *tp;
    Uint32 kind;
    Uint8 id;
    Sint32 ang;
    Sint32 d;
    Sint32 diff;
    Sint32 step;
    Sint8 c;
    NJS_POINT3 v;
    Uint16 n;
    Uint16 j;
    Uint32 idx;
    Float px, py;
    Float s, co;
    Float dx, dy;
    Float reach;
    Sint32 a;

    tp = 0;
    if (w->state != 0) {
        goto ended;
    }
    if ((stage_state_q.flags[6] & 8) != 0) {
        kind = 0;
        if ((w->hit_flags & 1) == 0) {
            kind = 4;
        }
        FUN_8c08c4f4(kind | 0x80, 0, &w->pos, 1.0f, 1.0f);
        w->state = 1;
        goto ended;
    }
    if (w->delay != 0) {
        w->delay--;
        if (w->target != 0xFF && FUN_8c08af48((Sint8)w->target) == 0) {
            if (FUN_8c08af8c((Sint8)w->target) != 0) {
                FUN_8c08adf0((Sint8)w->target, w->hit_flags);
            }
            w->target = 0xFF;
            w->target2 = 0xFF;
        }
        if (w->target == 0xFF) {
            id = FUN_8c08ac44(&w->pts[0], 0);
            w->target = id;
            w->target2 = id;
            if (w->target != 0xFF) {
                FUN_8c08adb0((Sint8)w->target, w->hit_flags);
            }
        }
        if (ships_q[w->player]->state < 3) {
            w->pos.x += ships_q[w->player]->d_pos[0];
            w->pos.y += ships_q[w->player]->d_pos[1];
            for (c = 0; c < w->head; c++) {
                w->ring[c][0] += ships_q[w->player]->d_pos[0];
                w->ring[c][1] += ships_q[w->player]->d_pos[1];
            }
        }
    } else {
        if (w->target == 0xFF && (w->pos.x < -30.0f || w->pos.x > 30.0f || w->pos.y < -40.0f || w->pos.y > 40.0f)) {
            w->state = 1;
            goto ended;
        }
        if (w->target != 0xFF) {
            if (FUN_8c08af48((Sint8)w->target) != 0) {
                tp = FUN_8c08ae30((Sint8)w->target);
                w->aim = (Sint32)(atan2f(-(tp[0] - w->pos.x), tp[1] - w->pos.y) * 10430.381f);
                goto steer;
            }
            if (FUN_8c08af8c((Sint8)w->target) != 0) {
                FUN_8c08adf0((Sint8)w->target, w->hit_flags);
            }
            w->target = 0xFF;
            w->target2 = 0xFF;
        }
        id = FUN_8c08ac44(&w->pos, 0);
        if (id != 0xFF) {
            tp = FUN_8c08ae30(id);
            ang = (Sint32)(atan2f(-(tp[0] - w->pos.x), tp[1] - w->pos.y) * 10430.381f);
            d = angle_diff(ang, w->heading);
            if (d <= 0) {
                d = -d;
            }
            if (d < 0x2000) {
                w->target = id;
                w->target2 = id;
                FUN_8c08adb0((Sint8)w->target, w->hit_flags);
                w->aim = ang;
                w->dir = 0;
            } else {
                tp = 0;
            }
        }
    }
steer:
    diff = angle_diff(w->aim, w->heading);
    a = diff;
    if (a <= 0) {
        a = -a;
    }
    if (w->dir == 0) {
        w->dir = diff > 0 ? 1 : 2;
        w->turn = 0x400;
    }
    w->turn += 40;
    if (w->turn > 0x2000) {
        w->turn = 0x2000;
    }
    step = w->turn;
    if (step >= a) {
        w->dir = diff > 0 ? 1 : 2;
        if (w->dir == 1) {
            w->heading += a >> 1;
        } else {
            w->heading -= a >> 1;
        }
    } else if (w->dir == 1) {
        w->heading += step;
    } else {
        w->heading -= step;
    }
    d = angle_diff(w->aim, w->heading);
    if (d <= 0) {
        d = -d;
    }
    if (d > 0x2800) {
        w->speed *= 0.925f;
        if (w->speed < 0.75f) {
            w->speed = 0.75f;
        }
    } else {
        w->speed *= 1.25f;
        if (w->speed > 3.5f) {
            w->speed = 3.5f;
        }
    }
    if (tp != 0) {
        dx = tp[0] - w->pos.x;
        dy = tp[1] - w->pos.y;
        reach = w->speed * 1.25f;
        if (!(dx * dx + dy * dy > reach * reach) && w->turn > d) {
            w->pos.x = tp[0];
            w->pos.y = tp[1];
            goto moved;
        }
    }
    v.x = 0.0f;
    v.y = w->speed;
    v.z = 0.0f;
    njPushMatrixEx();
    njRotateZ(0, w->heading);
    njCalcPointEx(&v, &w->vel);
    njPopMatrixEx();
    w->pos.x += w->vel.x;
    w->pos.y += w->vel.y;
moved:
    w->ring[w->head][0] = w->pos.x;
    w->ring[w->head][1] = w->pos.y;
    goto ribbon;
ended:
    if (w->state == 1) {
        if (w->target != 0xFF && FUN_8c08af48((Sint8)w->target) != 0) {
            FUN_8c08adf0((Sint8)w->target, w->hit_flags);
        }
        w->head--;
        w->head &= 0xF;
        if ((w->hit_state & 0x80) != 0) {
            kind = (w->hit_flags & 1) != 0 ? 0 : 4;
            FUN_8c08c4f4(kind | 0x80, 0, &w->pos, 1.0f, 1.0f);
        }
        w->len--;
        if (w->len <= 1) {
            task_end(w);
            return;
        }
        w->state = 2;
    } else {
        if (w->life < 16) {
            task_end(w);
            return;
        }
        w->len--;
        if (w->len <= 1) {
            task_end(w);
            return;
        }
        w->life -= 16;
    }
ribbon:
    if (w->state == 0 && w->len < 16) {
        w->len++;
    }
    if (w->len >= 2) {
        if (w->state != 0) {
            w->t0 = (Float)(16 - w->len) * 0.06666667f;
            n = w->len << 1;
            w->dt = (1.0f - w->t0) / (Float)(w->len - 1);
        } else {
            w->t0 = 0.0f;
            if (w->len < 16) {
                n = w->len << 1;
                w->dt = 1.0f / (Float)(w->len - 1);
            } else {
                n = 32;
                w->dt = 0.06666667f;
            }
        }
        idx = w->head;
        for (j = 0; j < n; j += 2) {
            if (j == 0) {
                ang = w->heading + 0x8000;
            } else {
                ang = (Sint32)(atan2f(-(w->ring[idx][0] - px), w->ring[idx][1] - py) * 10430.381f);
            }
            s = njSin(ang);
            co = njCos(ang);
            w->pts[1 + j].x = w->ring[idx][0] - co * 1.0f;
            w->pts[1 + j].y = w->ring[idx][1] - s * 1.0f;
            w->pts[2 + j].x = w->ring[idx][0] + co * 1.0f;
            w->pts[2 + j].y = w->ring[idx][1] + s * 1.0f;
            px = w->ring[idx][0];
            py = w->ring[idx][1];
            idx = (idx - 1) & 0xF;
        }
    }
    if (w->state == 0) {
        w->head++;
        w->head &= 0xF;
    }
}

/* 8C0894CC: makes a homing laser (task 8C088D44/8C088B48, work 0x284, list 2) at pos, speed, heading (an angle)
   and the player's side (player 1's flags get bit 3); it takes a target at once if there is one */
void laser_create(Float speed, Uint8 player, Uint32 flags, NJS_POINT3 *pos, Sint32 heading)
{
    Laser *w;
    Uint8 id;
    Uint16 i;
    Sint32 dist;

    w = task_create(laser_update, laser_draw, sizeof(Laser), 2);
    if (w == 0) {
        return;
    }
    if (player != 0) {
        flags |= 8;
    }
    w->player = player;
    w->pos.x = pos->x;
    w->pts[0].x = pos->x;
    w->pos.y = pos->y;
    w->pts[0].y = pos->y;
    w->pos.z = pos->z;
    w->pts[0].z = pos->z;
    w->speed = speed;
    w->heading = heading;
    w->dir = 0;
    w->state = 0;
    FUN_8c08a394(&w->hit_mode, flags, 1, 10, DAT_8c0e0418, 0);
    w->hit_mode |= 0x101;
    w->target = 0xFF;
    id = FUN_8c08ac44(&w->pts[0], 0);
    w->target = id;
    w->target2 = id;
    if (w->target != 0xFF) {
        FUN_8c08adb0((Sint8)w->target, w->hit_flags);
        w->dir = 0;
    }
    w->delay = 12;
    if (w->heading > 0) {
        w->aim = -((heading - 0x8000) >> 1);
    } else {
        w->aim = -((heading + 0x8000) >> 1);
    }
    w->turn = 0x28;
    w->head = 0;
    w->len = 0;
    dist = DAT_8c1e7e90->dist;
    for (i = 0; i < 32; i += 2) {
        w->pts[1 + i].z = (Float)-dist;
        w->pts[2 + i].z = (Float)-dist;
    }
    w->ring[w->head][0] = w->pos.x;
    w->ring[w->head][1] = w->pos.y;
    w->vel.z = 0.0f;
    w->vel.y = 0.0f;
    w->vel.x = 0.0f;
    w->life = 0xFF;
    w->head++;
}
