/* beam_gun.c: a gun on the ground that fires a beam (beam_gun.h): its draw and its update */
#include "sdk.h"
#include "task.h"
#include "camera.h"
#include "sound.h"
#include "collide.h"
#include "obj_draw.h"
#include "body.h"
#include "beam_gun.h"

/* 8C0B0330: the beam gun's draw (task beam_gun_draw, list 3): its model at its place less the camera's distance,
   turned about X and by its angle about Y; its draw result is kept, and a gun the model does not come out of (0) adds
   its hit object to side 3 */
void beam_gun_draw(void *work)
{
    BeamGun *w = work;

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

/* 8C0B03D0: the beam gun's update (task beam_gun_update, list 3): it drifts down with the stage and places its fire
   point by its matrix. State 0 waits until it is above its stop height, then state 1 fires a beam (lbeam_make, with its
   side by its team) and sets the sound's count (15 when its timer is up, else 0); state 2 counts the sound down and
   plays it at 0, and ends when the gun is below 0 and drawn */
void beam_gun_update(void *work)
{
    BeamGun *w = work;
    NJS_POINT3 a;
    Uint8 n;

    w->pos.y = w->pos.y + *(Float *)0x8C200DF4;
    njPushMatrixEx();
    a = *(NJS_POINT3 *)0x8C0EEC08;
    njTranslateEx(&w->pos);
    njRotateZ(0, w->angle);
    njCalcPointEx(&a, &w->fire);
    njPopMatrixEx();
    if (w->state == 0) {
        if (w->pos.y < w->stop) {
            w->state = w->state + 1;
        }
    } else if (w->state == 1) {
        w->beam = 0;
        lbeam_make(0.5f, 1, (w->hit.team & 1) == 0 ? 0x22 : 0x11, (Sint32)w, (Sint32)&w->fire,
                   (Sint32)&w->angle, (Sint32)&w->beam, 15);
        if (w->timer == 0) {
            w->snd = 0;
        } else {
            w->snd = 15;
        }
        w->state = w->state + 1;
    } else if (w->state == 2) {
        if (w->snd != 0) {
            n = w->snd - 1;
            w->snd = n;
            if (n == 0) {
                snd_midi_play(&w->pos, 0x107);
            }
        }
        if (w->pos.y < 0.0f && w->model != 0) {
            task_end(w);
        }
    }
}
