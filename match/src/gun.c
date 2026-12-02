/* gun.c: a gun on the ground (gun.h): its draw, its update (the scroll, the fire, the burst) and its make */
#include "sdk.h"
#include "task.h"
#include "camera.h"
#include "sound.h"
#include "collide.h"
#include "obj_draw.h"
#include "ikmath.h"
#include "debris.h"
#include "piece_fx.h"
#include "kill_burst.h"
#include "spray.h"
#include "area.h"
#include "body.h"
#include "gun.h"

/* 8C0AFFC8: the gun's draw (task gun_draw, list 3): its model at its place less the camera's distance, turned about
   X and by its angle about Y; its draw result is kept, and a gun the model does not come out of (0) adds its hit
   object to side 3 */
void gun_draw(void *work)
{
    Gun *w = work;

    njPushMatrixEx();
    njTranslate(0, w->pos.x, w->pos.y, w->pos.z - (Float)DAT_8c1e7e90->dist);
    njRotateX(0, 0x4000);
    njRotateY(0, w->angle);
    w->model = (Uint8)obj_model_draw(0x8000001, 0x9000a, (DrawObj *)&w->hit);
    if (w->model == 0) {
        hit_list_add(3, &w->hit);
    }
    njPopMatrixEx();
}

/* 8C0B0068: the gun's update (task gun_update, list 3): it drifts down with the stage; it stays while it is above -40
   or not drawn, else ends. Its fire point and its hit point are placed by its matrix. Shot down (hit points 0) it
   bursts with sparks and a sound and ends. Else, when its hit point is in an area it bursts too; when not, and the
   stage's flag is up, it stops firing, and while it fires a round of sparks and debris goes off each 16 frames */
void gun_update(void *work)
{
    Gun *w = work;
    NJS_POINT3 a, b, v;
    Sint32 probe;
    Uint8 old;

    if (-40.0f <= w->pos.y || w->model == 0) {
        w->pos.y = w->pos.y + *(Float *)0x8C200DF4;
        njPushMatrixEx();
        a = *(NJS_POINT3 *)0x8C0EEBE0;
        b = *(NJS_POINT3 *)0x8C0EEBEC;
        njTranslateEx(&w->pos);
        njRotateZ(0, w->angle);
        njCalcPointEx(&a, &w->fire);
        njCalcPointEx(&b, &w->hit_pt);
        njPopMatrixEx();
        if (w->hit.hp == 0) {
            w->fire.z = w->fire.z + 2.5f;
            kill_fx(0x41, (Uint8 *)&w->hit, &w->fire, (Uint32)&w->vel, 1.5f, 5);
            snd_shot_play(&w->pos, 6);
            task_end(w);
        } else {
            probe = area_probe((Float *)&w->hit_pt);
            if (probe == 0) {
                if ((*(Uint8 *)0x8C1E7D50 & 4) != 0) {
                    w->state = 0;
                }
                if (w->state != 0) {
                    old = w->timer;
                    w->timer = old + 1;
                    if ((old & 0xF) == 0) {
                        njPushMatrixEx();
                        njUnitMatrix(0);
                        polar_point(0.3f, w->angle, &v);
                        njPopMatrixEx();
                        v.y = v.y + *(Float *)0x8C200DF4;
                        debris_create((w->hit.team & 1) == 0 ? 0x22 : 0x11, &w->fire, &v);
                        piece_spawn((w->hit.team & 2) == 0 ? 7 : 4, w, &w->fire, 0.25f, 10.0f);
                    }
                }
            } else {
                w->fire.z = w->fire.z + 2.5f;
                kill_burst(1.5f, 0x41, &w->fire, &w->vel, 5);
                snd_shot_play(&w->fire, 0x102);
                task_end(w);
            }
        }
    } else {
        task_end(w);
    }
}

/* 8C0B0298: makes a gun (gun_update, gun_draw, work 0x84, list 3) from its spec (0x3F: the spec's flag): when the flag
   is 0, or the setting at 8C174E18 is on. Its parts are made from the spec (part_make), its velocity is (0, the drift,
   0), it is set firing */
void gun_make(Uint8 *spec)
{
    Gun *w;

    if (spec[0x3F] == 0 || *(Uint8 *)0x8C174E18 != 0) {
        w = task_create(gun_update, gun_draw, 0x84, 3);
        if (w != 0) {
            w->unk_69 = 0;
            part_make((Uint8 *)w, (Sint32 *)spec, 10, (Sint32)0x8C0EEBF8, (Sint32)0x8C0EEC00);
            w->vel.x = 0.0f;
            w->vel.y = *(Float *)0x8C200DF4;
            w->vel.z = 0.0f;
            w->state = 1;
            w->timer = 0;
        }
    }
}
