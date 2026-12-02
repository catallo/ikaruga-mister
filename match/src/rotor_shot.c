/* rotor_shot.c: a rotor's shot (rotor_shot.h). rotor_shot_make makes it (list 3, work 0x68, update rotor_shot_update, draw rotor_shot_draw); rotor_shot_draw draws its object in the rotor's sub-model matrix, turned by its
   angle, and puts it in side 3's hit list; rotor_shot_burst makes its burst of bullets from the rotor's place, with a
   sound. */
#include "sdk.h"
#include "task.h"
#include "model.h"
#include "obj_draw.h"
#include "object.h"
#include "collide.h"
#include "bullet.h"
#include "sound.h"
#include "ikmath.h"
#include "game.h"
#include "lamp_update.h"
#include "piece_fx.h"
#include "stage_bar.h"
#include "rotor_shot.h"

extern Uint32 rand16(void);                         /* 8C079530 */
extern Float rand_f(void);                          /* 8C07954C: -1 to 1 */
extern Uint8 DAT_8c174e18;                          /* 8C174E18: the stage setting byte */
extern Uint16 DAT_8c0f36cc[];                       /* 8C0F36CC: three steps by the setting (4, 8, 16 ...) */

/* fields of the rotor not in rotor.h yet */
#define R8(r, o) (*((Uint8 *)(r) + (o)))
#define R16(r, o) (*(Uint16 *)((Uint8 *)(r) + (o)))
#define R32(r, o) (*(Sint32 *)((Uint8 *)(r) + (o)))
#define RF(r, o) (*(Float *)((Uint8 *)(r) + (o)))
extern HitPart DAT_8c0f36ec[];                      /* 8C0F36EC: the shot's hit parts */

/* 8C0B3B60: a rotor shot's draw. In the rotor's sub-model matrix (+0xD0) turned by its angle: its object (flag 0, the
   object's draw with 0x40000) or its model (0x40001, with 0x10000 when the team's bit 1 is set); then the hit list
   (side 3) */
void rotor_shot_draw(void *work)
{
    RotorShot *w = work;

    njPushMatrixEx();
    njSetMatrix(0, &w->rotor->matrix2);
    njRotateY(0, w->angle);
    if (w->mode == 0) {
        obj_model_draw(1, 0x40000, (DrawObj *)&w->hit);
    } else {
        model_draw(((w->hit.team & 2) == 0 ? 0 : 0x10000) | 1, 0x40001);
    }
    hit_list_add(3, &w->hit);
    njPopMatrixEx();
}

/* 8C0B3BFC: a rotor shot's burst: a ring of 8 bullets (bullet_burst_b) from the rotor's place (+0x54, with z plus dz)
   and the shot's direction (the rotor's spin_b plus the shot's angle, 0x400 on), at a speed of recoil[2] / 100 in the
   opposite quarter; sound 13 at the burst's place. The length is in fr4 and dz in fr5 (the caller's) */
void rotor_shot_burst(Float len, RotorShot *w, Float dz)
{
    Rotor *r = w->rotor;
    Angle ang;
    NJS_POINT3 pt, vel;

    ang = r->spin_b + w->angle + 0x400;
    polar_point(len, ang, &pt);
    pt.x = pt.x + r->pos.x;
    pt.y = pt.y + r->pos.y;
    pt.z = r->pos.z + dz;
    polar_point((Float)r->recoil[2] * 0.01f, ang + 0x4000, &vel);
    bullet_burst_b(&pt, &vel, 8, 1.25f, 1.25f);
    snd_shot_play(&pt, 13);
}

/* 8C0B3CB0: a rotor shot's update. Its rotor gone: ends. Mode 0: with its hit points out and the rotor's +0x15 clear it
   bursts (rotor_shot_burst, 32.5, dz 5), goes to mode 1, and the rotor's counters at +0x3C/+0x3E take the setting's step
   (+0x3E twice), +5 down, and +7 (team bit 0 clear) or +6 down. Its stage event (stage_bar_set); then by state: 0 waits for
   the rotor's +0x16 (clearing bit 1 and 7 of its kind, 0x82) and zeroes its spot index and timer; 1, with the rotor's
   +0x15 clear, counts its timer and at 16 less 4 times the setting fires: a lamp (lamp_make, the team's 0x11 or 0x22, the
   rotor's speed at +0x44) from the rotor's angle plus 0x8000 and a piece (piece_spawn 7 or 4, speed 0.25, size 20) at
   spot a (index 0, 1) or b (2, 3), then the index on (wrapping at 4). Then the two spots are placed again, 30 out at
   +-0x400 from the rotor's place. Mode 1: when the rotor's sub_count is 1 it sets its byte 6 to 1 to 8 (random); above 1
   it counts that down, and at 0 (team bit 0 set) bursts once more (27.5 + 2.5 random, dz 17.5) and ends. */
void rotor_shot_update(void *work)
{
    RotorShot *w = work;
    Rotor *r = w->rotor;
    NJS_POINT3 pt;
    LampWork *lamp;
    Sint32 ang;
    Uint32 team, kind;
    Float speed;

    if (((Task *)r - 1)->dying != 0) {
        task_end(w);
        return;
    }
    if (w->mode == 0) {
        if (w->hit.hp == 0 && R8(r, 0x15) == 0) {
            rotor_shot_burst(32.5f, w, 5.0f);
            w->mode = 1;
            R16(r, 0x3C) = R16(r, 0x3C) + DAT_8c0f36cc[DAT_8c174e18];
            R16(r, 0x3E) = R16(r, 0x3E) + DAT_8c0f36cc[DAT_8c174e18] * 2;
            R8(r, 5) = R8(r, 5) - 1;
            if ((w->hit.team & 1) == 0) {
                R8(r, 7) = R8(r, 7) - 1;
            } else {
                R8(r, 6) = R8(r, 6) - 1;
            }
        }
        stage_bar_set(&w->hit);
        if (w->state == 0) {
            if (R8(r, 0x16) != 0) {
                w->hit.kind = w->hit.kind & 0xFF7D;
                w->state++;
            }
            w->idx = 0;
            w->timer = 0;
        } else if (w->state == 1 && R8(r, 0x15) == 0 && (w->timer = w->timer + 1, w->timer == (Uint16)(16 - DAT_8c174e18 * 4))) {
            kind = (w->hit.team & 1) == 0 ? 0x22 : 0x11;
            speed = RF(r, 0x44);
            ang = r->spin_b + w->angle + 0x8000 + R32(r, 0x40);
            polar_point(1.5f, ang, &pt);
            if (w->idx < 2) {
                pt.x = pt.x + w->pt_a.x;
                pt.y = pt.y + w->pt_a.y;
                pt.z = w->pt_a.z;
                lamp = lamp_make(kind, &pt.x, ang, speed);
                piece_spawn((w->hit.team & 1) == 0 ? 4 : 7, w, &w->pt_a, 0.25f, 20.0f);
            } else {
                pt.x = pt.x + w->pt_b.x;
                pt.y = pt.y + w->pt_b.y;
                pt.z = w->pt_b.z;
                lamp = lamp_make(kind, &pt.x, ang, speed);
                piece_spawn((w->hit.team & 1) == 0 ? 4 : 7, w, &w->pt_b, 0.25f, 20.0f);
            }
            lamp->margin = 10.0f;
            w->idx++;
            if (w->idx == 4) {
                w->idx = 0;
            }
            w->timer = 0;
        }
        polar_point(30.0f, r->spin_b + w->angle + 0x400, &w->pt_a);
        w->pt_a.x = w->pt_a.x + r->pos.x;
        w->pt_a.y = w->pt_a.y + r->pos.y;
        w->pt_a.z = 0.0f;
        polar_point(30.0f, r->spin_b + w->angle - 0x400, &w->pt_b);
        w->pt_b.x = w->pt_b.x + r->pos.x;
        w->pt_b.y = w->pt_b.y + r->pos.y;
        w->pt_b.z = 0.0f;
    } else if (r->sub_count != 0) {
        if (r->sub_count == 1) {
            w->unk_06 = (rand16() & 7) + 1;
        } else {
            w->unk_06--;
            if (w->unk_06 == 0) {
                if ((w->hit.team & 1) != 0) {
                    rotor_shot_burst(rand_f() * 2.5f + 27.5f, w, 17.5f);
                }
                task_end(w);
            }
        }
    }
}

/* 8C0B4088: makes a rotor shot (task rotor shot update and draw, list 3, work 0x68) of the rotor, its angle, and its
   side (0: team 0x35, else 0x36): its object (obj_make, hp 0x78, power 1, kind |= 0x182); its mode 0 and its byte 6 0 */
void rotor_shot_make(Rotor *rotor, Uint8 side, Sint32 angle)
{
    RotorShot *w = task_create(rotor_shot_update, rotor_shot_draw, 0x68, 3);

    if (w != 0) {
        w->state = 0;
        w->rotor = rotor;
        w->angle = angle;
        obj_make(w, &w->hit, side == 0 ? 0x35 : 0x36, 0x78, 1, DAT_8c0f36ec, DAT_8c0f36ec);
        w->hit.kind = w->hit.kind | 0x182;
        w->mode = 0;
        w->unk_06 = 0;
    }
}
