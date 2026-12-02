/* tumbler.c: a tumbling enemy (match/include/tumbler.h). Its update flies it on its curve (the angle up by its step,
   place by sin between its two places), turns it and counts its life down; at the end, or when its hit points are
   gone or the stage's flags say so, it blows up (explode_at), with 20 pieces of debris round it. Its draw: its
   sprite, two flashes and its model. */
#include "sdk.h"
#include "task.h"
#include "camera.h"
#include "sprite.h"
#include "object.h"
#include "obj_draw.h"
#include "debris.h"
#include "explode_fx.h"
#include "ikmath.h"
#include "tumbler.h"

extern Uint8 stage_state_q[];                         /* 8C1E7D24: the stage's state (flags at +0x2C) */
extern Uint8 DAT_8c0e70e4[];                          /* 8C0E70E4: the hit object's first bounds of parts */
extern Uint8 DAT_8c0e70ec[];                          /* 8C0E70EC: its second bounds of parts */
extern Uint32 rand16(void);                           /* 8C079530 */

/* 8C09C8A8: a tumbler's update: it blows up when its hit points are gone or the stage flags say so (2); else it
   flies on: its angle up by its step (to 0x4000), its place between its two places by sin, its target's y down; it
   turns; its life down a frame, and at 0 it blows up with 20 pieces of debris; else its scale grows */
void tumbler_update(void *work)
{
    Tumbler *t = work;
    Float s;
    Uint32 flags;
    Sint32 angle;
    Sint32 i;

    if (t->hit.hp == 0 || (stage_state_q[0x2C] & 2) != 0) {
        explode_at(t);
        task_end(t);
        return;
    }
    if (t->angle < 0x4000) {
        t->angle = t->angle + t->step;
        if (0x4000 < t->angle) {
            t->angle = 0x4000;
        }
        s = njSin(t->angle);
        t->pos.x = s * t->to.x + t->from.x * (1.0f - s);
        t->pos.y = s * t->to.y + t->from.y * (1.0f - s);
        s = njSin(0x4000 - t->angle);
        t->pos.z = t->to.z * (1.0f - s) + t->from.z * s;
    }
    t->to.y = t->to.y - 0.05f;
    angle = ((0x4000 - t->angle) >> 3) + 0x400;
    t->rot[0] = t->rot[0] + angle;
    t->rot[2] = t->rot[2] + (angle >> 1);
    t->life = t->life - 1;
    if (t->life < 0x3C) {
        t->fade_a = t->fade_a + 2;
        t->size_a = t->size_a + 0.025f;
        if ((t->life & 3) == 0) {
            t->spin = rand16();
        }
    }
    if (t->life < 0x1E) {
        t->fade_b = t->fade_b + 6;
        t->size_b = t->size_b - 0.06f;
    }
    if (t->life == 0) {
        flags = (t->hit.team & 1) == 0 ? 0x22 : 0x11;
        angle = 0x666;
        for (i = 0; i < 20; i++) {
            debris_create_at(0.65f, flags, &t->pos, angle);
            angle = angle + 0xCCC;
        }
        explode_at(t);
        task_end(t);
    } else {
        if (1.25f <= t->scale.x) {
            t->scale.x = 1.0f;
        } else {
            t->scale.x = t->scale.x + 0.025f;
        }
        t->scale.y = t->scale.x;
    }
}

/* 8C09C658: a tumbler's draw: its sprite (0xA0 colour, at its place in front of the camera, bank by the team), the
   first flash (its colour fade_a, while fade_a is not 0), the second flash (fade_b), then its model turned by its
   three angles */
void tumbler_draw(void *work)
{
    Tumbler *t = work;
    NJS_POINT2 flash;
    Uint32 bank;

    njPushMatrixEx();
    njTranslate(0, t->pos.x, t->pos.y, t->pos.z - (Float)DAT_8c1e7e90->dist);
    bank = (t->hit.team & 1) != 0 ? 0x870000 : 0x840000;
    ((Uint8 *)&draw_color_a)[3] = 0xA0;
    sprite_draw_here_nearer(-0.5f, 0x20000002 | bank, 0x10A02, &t->scale, 0);
    if (t->fade_a != 0) {
        ((Uint8 *)&draw_color_a)[3] = t->fade_a;
        flash.x = t->size_a;
        flash.y = t->size_a;
        sprite_draw_here_nearer(10.0f, 0x21000002 | bank, 0x10900, &flash, t->spin);
    }
    if (t->fade_b != 0) {
        ((Uint8 *)&draw_color_a)[3] = t->fade_b;
        flash.x = t->size_b;
        flash.y = t->size_b;
        sprite_draw_here_nearer(10.0f, 0x21000002 | bank, 0x10903, &flash, 0);
    }
    njRotateX(0, t->rot[0]);
    njRotateY(0, t->rot[1]);
    njRotateZ(0, t->rot[2]);
    obj_model_draw(1, 0x30001, (DrawObj *)&t->hit);
    njPopMatrixEx();
}

/* 8C09CADC: makes a tumbler (task on list 3, work 0x94) flying from one place to another (its angle steps by
   step a frame), with a life; side 0 is team 0x35, else 0x36 */
Tumbler *tumbler_create(NJS_POINT3 *from, NJS_POINT3 *to, Sint32 step, Uint8 side, Uint16 life)
{
    Tumbler *t;

    t = task_create(tumbler_update, tumbler_draw, 0x94, 3);
    if (t != 0) {
        t->pos = *from;
        t->rot[0] = rand16();
        t->rot[1] = (rand16() & 0x3FFF) - 0x2000;
        t->rot[2] = rand16();
        t->from = *from;
        t->to = *to;
        t->angle = 0;
        t->step = step;
        t->scale.x = 0.0f;
        t->scale.y = 0.0f;
        t->fade_a = 0;
        t->fade_b = 0;
        t->size_a = 0.5f;
        t->spin = rand16();
        t->size_b = 2.0f;
        t->life = life;
        if (side == 0) {
            obj_make(t, &t->hit, 0x35, 0x14, 1, (HitPart *)DAT_8c0e70e4, (HitPart *)DAT_8c0e70ec);
        } else {
            obj_make(t, &t->hit, 0x36, 0x14, 1, (HitPart *)DAT_8c0e70e4, (HitPart *)DAT_8c0e70ec);
        }
        t->hit.kind = t->hit.kind | 8;
    }
    return t;
}
