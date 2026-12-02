/* debris.c: the debris thrown out when a bullet goes: a task on list 4 (debris_create) that flies on by its speed
   and spins; it ends off the field, or when it hits, with a burst of hit effects (debris_burst), or as a puff of
   absorbed bullets when its life is out (absorb_puff_one). Its draw is a sprite at its place, turning, with a
   wobble of its depth by the frame. obj74_draw is the draw of another task of 0x74 bytes (its update is not here). */
#include "sdk.h"
#include "task.h"
#include "camera.h"
#include "collide.h"
#include "game.h"
#include "sprite.h"
#include "ikmath.h"
#include "area.h"
#include "object.h"
#include "piece_fx.h"
#include "absorb.h"
#include "debris.h"

extern Uint8 DAT_8c1e7d50;                          /* 8C1E7D50: a stage flag (bit 1: the debris is kept) */
extern Uint8 DAT_8c0e080c[];                        /* 8C0E080C: the part's data (its parts) */
extern void *task_create(void (*update)(void *), void (*draw)(void *), long size, long list);

/* the wobble of a draw's depth, as a macro (not a routine of the game): one way for kind bit 0 set, the other for it
   clear, by the frame's bit 0 */
#define WOBBLE(kind, depth) \
    ((((kind) & 1) != 0) ? ((depth) + ((g_frame & 1) != 0 ? -0.00005f : 0.00005f)) \
                         : ((depth) + ((g_frame & 1) != 0 ? 0.00005f : -0.00005f)))

/* 8C09093C: a burst of hit effects at the debris, flying on at half its speed: kind 7 for kind bit 0 set, else 4 */
void debris_burst(Debris *d)
{
    NJS_POINT3 half;
    Uint8 kind;

    kind = (d->part[2] & 1) == 0 ? 4 : 7;
    half.x = d->vel.x * 0.5f;
    half.y = d->vel.y * 0.5f;
    half.z = d->vel.z * 0.5f;
    shot_hit_create(kind, (NJS_POINT3 *)d, &half, 0.25f, 20.0f);
}

/* 8C090D40: the debris' draw: its sprite at its place (in front of the camera), turned, its depth wobbled, and its
   part's hit list entry */
void debris_draw(void *work)
{
    Debris *d = work;

    njPushMatrixEx();
    njTranslate(0, d->pos.x, d->pos.y, d->pos.z - (Float)DAT_8c1e7e90->dist);
    sprite_draw_here_z(WOBBLE(d->part[2], d->depth), d->flags, 0x11200, 0, d->angle);
    hit_list_add(4, (HitObj *)d->part);
    njPopMatrixEx();
}

/* 8C090E04: the debris' update: ends off the field (30 by 40 beyond its margin), or when its life is out (a puff of
   one bullet); when it is out of the stage's area or on a side, it bursts; else it flies on and spins */
void debris_update(void *work)
{
    Debris *d = work;
    Float m;

    m = d->margin;
    if (d->pos.x < -30.0f - m || m + 30.0f < d->pos.x || d->pos.y < -40.0f - m || m + 40.0f < d->pos.y) {
        task_end(d);
        return;
    }
    if (*(Uint16 *)(d->part + 8) == 0) {
        absorb_puff_one((AbsorbSrc *)d);
        task_end(d);
        return;
    }
    if (area_probe((Float *)d) == 0 && d->part[3] == 0 && (DAT_8c1e7d50 & 2) == 0) {
        d->pos.x = d->pos.x + d->vel.x;
        d->pos.y = d->pos.y + d->vel.y;
        d->angle = d->angle + 0x200;
    } else {
        debris_burst(d);
        task_end(d);
    }
}

/* 8C090EF4: makes a debris (task debris_update, debris_draw, work 0x68, list 4) at pos, flying at vel, its sprite
   flags from flags: its depth is pos's z, or 1.0004 when that is 0 */
Debris *debris_create(Uint32 flags, NJS_POINT3 *pos, NJS_POINT3 *vel)
{
    Debris *d;

    d = task_create(debris_update, debris_draw, 0x68, 4);
    if (d != 0) {
        d->pos.x = pos->x;
        d->pos.y = pos->y;
        if (pos->z == 0.0f) {
            *(Uint32 *)&d->depth = 0x3F801062;          /* 1.0005 as the game has it */
        } else {
            d->depth = pos->z;
        }
        d->pos.z = 0.0f;
        d->vel = *vel;
        d->margin = 0.0f;
        obj_init((HitObj *)d->part, flags, 1, 1, (HitPart *)DAT_8c0e080c, (HitPart *)DAT_8c0e080c);
        d->flags = (((d->part[2] & 1) == 0) ? 0x10000 : 0) | 0x800000;
        d->angle = 0;
    }
    return d;
}

/* 8C090FCC: a debris at pos, flying at speed in the direction angle (through a unit matrix) */
void debris_create_at(Float speed, Uint32 flags, NJS_POINT3 *pos, Angle ang)
{
    NJS_POINT3 v;

    njPushMatrixEx();
    njUnitMatrix(0);
    polar_point(speed, ang, &v);
    njPopMatrixEx();
    debris_create(flags, pos, &v);
}

/* 8C091028: the draw of a task of 0x74 bytes (its update is at 8C0910FC): its sprite (flags, the id: the base at +0x68
   and the kind at +0x60, the scale at +0x70) at its place, turned, its depth wobbled, and its part's hit list entry */
void obj74_draw(void *work)
{
    Uint8 *p = work;

    njPushMatrixEx();
    njTranslate(0, *(Float *)(p + 0), *(Float *)(p + 4), *(Float *)(p + 8) - (Float)DAT_8c1e7e90->dist);
    sprite_draw_here_z(WOBBLE(p[0x22], *(Float *)(p + 0xC)), *(Uint32 *)(p + 0x6C),
                       *(Sint32 *)(p + 0x68) + p[0x60], *(NJS_POINT2 **)(p + 0x70), *(Angle *)(p + 0x64));
    hit_list_add(4, (HitObj *)(p + 0x20));
    njPopMatrixEx();
}
