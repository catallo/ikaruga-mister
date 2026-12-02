/* wheel_shot.c: a shot from the boss wheel's arm (wheel_shot.h). Its place is on its angle from the wheel's place, its
   radius growing to 12.5 and then (phase 1) wisps flying from its far point every 12 frames, then closing to 7.5; it
   ends when its timer has run out and its phase has ended. Drawn as the object at its place, and a hit when it is drawn. */
#include "sdk.h"
#include "task.h"
#include "camera.h"
#include "sprite.h"
#include "spray.h"
#include "model.h"
#include "obj_draw.h"
#include "collide.h"
#include "sound.h"
#include "stage_bar.h"
#include "kill_burst.h"
#include "wisp.h"
#include "boss_wheel.h"
#include "wheel_shot.h"

#define WHEEL_U8(w, o) (*(Uint8 *)((Uint8 *)(w) + (o)))     /* a byte of the wheel (by its offset) */

/* 8C0BB648: a shot's draw: its place (x, y, and the wheel's distance from the camera) and its turn about x and its angle;
   its object drawn (obj_model_draw 0x48000001, 0x20004): its result kept at +0, and when it is 0 the object is a hit in side 3 */
void wheel_shot_draw(void *work)
{
    WheelShot *s = work;

    njPushMatrixEx();
    njTranslate(0, s->x, s->y, s->z - (Float)DAT_8c1e7e90->dist);
    njRotateX(0, 0x4000);
    njRotateY(0, s->angle);
    s->hit = obj_model_draw(0x48000001, 0x20004, (DrawObj *)&s->obj_flags);
    if (s->hit == 0) {
        hit_list_add(3, (HitObj *)&s->obj_flags);
    }
    njPopMatrixEx();
}

/* 8C0BB6E8: a shot's place: the previous place kept in its velocity, the new place on its angle from the wheel's place
   (its radius, and the far point 6.25 further out), then the velocity is the new place less the old one */
void wheel_shot_place(WheelShot *s)
{
    BossWheel *w = s->wheel;
    Float sn;
    Float cs;

    s->vx = s->x;
    s->vy = s->y;
    sn = njSin(s->angle);
    cs = njCos(s->angle);
    s->x = w->pos.x - sn * s->r;
    s->y = cs * s->r + w->pos.y;
    s->far[0] = w->pos.x - sn * (s->r + 6.25f);
    s->far[1] = cs * (s->r + 6.25f) + w->pos.y;
    s->vx = s->x - s->vx;
    s->vy = s->y - s->vy;
}

/* 8C0BB7A4: a shot's update. Each frame its object is staged (stage_bar_set). With its timer at 0 it goes off: the
   wheel's byte 7 goes down, a burst (kill_fx 0x42, from its place 3.5 further out, its velocity, speed 1.5, 10) and a
   sound (0x109), and it ends. Else by its phase: 0 grows its radius by 0.25 to 12.5, then its timer and object flags
   are set; 1 counts its timer, sends a wisp every 12 frames from its far point (kind 0x22, or 0x11 for odd flags), then,
   when the wheel's byte 13 is set, takes flags 0x82 and goes to phase 2; 2 shrinks its radius by 0.25 to 7.5, then it
   ends. The phase's frames are counted in t70; stage flag 4 counts the count. Its angle is the wheel's turn plus off */
void wheel_shot_update(void *work)
{
    WheelShot *s = work;
    BossWheel *w = s->wheel;

    stage_bar_set(&s->obj_flags);
    if (s->timer == 0) {
        WHEEL_U8(w, 7) = WHEEL_U8(w, 7) - 1;
        {
            Float sn = njSin(s->angle);
            Float cs = njCos(s->angle);
            NJS_POINT3 at;

            at.x = w->pos.x - sn * (s->r + 3.5f);
            at.y = cs * (s->r + 3.5f) + w->pos.y;
            at.z = 0.0f;
            s->vx = s->vx * 1.5f;
            s->vy = s->vy * 1.5f;
            kill_fx(0x42, (Uint8 *)&s->obj_flags, &at, (Uint32)(Uint8 *)&s->vx, 1.5f, 10);
        }
        snd_shot_play((NJS_POINT3 *)&s->x, 0x109);
        task_end(work);
        return;
    }
    if (s->phase == 0) {
        if (s->r < 12.5f) {
            s->r = s->r + 0.25f;
        } else {
            s->obj_flags = s->obj_flags & 0xFF7D;
            s->t70 = 0;
            s->phase = s->phase + 1;
        }
    } else if (s->phase == 1) {
        Uint16 t = s->t70;

        s->t70 = t + 1;
        if (t > 0x80) {
            if (s->wait == 0) {
                Uint32 kind;

                if ((s->obj_2a & 1) == 0) {
                    kind = 0x22;
                } else {
                    kind = 0x11;
                }
                wisp_aim_c(0.325f, kind, (NJS_POINT3 *)&s->far[0], s->angle);
                s->wait = s->count * 12;
            } else {
                s->wait = s->wait - 1;
            }
        }
        if (WHEEL_U8(w, 0xD) != 0) {
            s->obj_flags = s->obj_flags | 0x82;
            s->phase = s->phase + 1;
        }
    } else if (s->phase == 2) {
        if (s->r <= 7.5f) {
            task_end(work);
            return;
        }
        s->r = s->r - 0.25f;
    }
    if ((*(Uint8 *)0x8C1E7D50 & 4) != 0) {         /* the stage's flags byte 6 (stage_state_q) */
        s->count = s->count + 1;
    }
    s->angle = w->turn + s->off;
    wheel_shot_place(s);
}
