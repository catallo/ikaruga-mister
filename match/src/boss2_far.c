/* boss2_far.c: a piece of the second boss drawn farther off than the near ones (boss2_far_draw: its model at its place less
   the camera's distance, turned by its angles, and its second model under it when the first was drawn). Its task is made
   by boss2_far_make (update boss2_far_update, draw boss2_far_draw, work 0xD4 + extra, list 1) from the spec: its common
   part (part_make, 20), its hit marker, its area and its room pointer. Each frame its update either ends the piece when
   its hit points have run out (kill_fx_b and a sound) or runs its step; when the step says go on, the piece is probed
   by its area while it is above 37.5. The drops and sprays (boss2_drop.c, boss2_spray.c) are pieces with a step of
   their own. */
#include "sdk.h"
#include "task.h"
#include "camera.h"
#include "sound.h"
#include "spray.h"
#include "area.h"
#include "collide.h"
#include "obj_draw.h"
#include "model.h"
#include "stage_bar.h"
#include "body.h"
#include "boss2_far.h"

void hit_marker_make(void *owner, void *a, void *b, void *c, Float f);   /* 8C0A68F0 (shot_fx.c) */

/* 8C0AB22C: the piece's draw: its matrix (place less the camera's distance, turned by its angles) kept at +0x8C; its
   model (0x30006) drawn with its hit object, the answer kept in culled; when it was not culled its second model (0x30007)
   is drawn 8 below, turned to the back when its hit object's flag 2 is set */
void boss2_far_draw(void *work)
{
    Boss2Far *w = work;

    njPushMatrixEx();
    njTranslate(0, w->p.pos.x, w->p.pos.y, w->p.pos.z - (Float)DAT_8c1e7e90->dist);
    njRotateX(0, w->p.rot_x);
    njRotateY(0, w->p.rot_y);
    njRotateZ(0, w->p.rot_z);
    njGetMatrix(&w->matrix);
    w->p.culled = obj_model_draw(0x8000001, 0x30006, (DrawObj *)&w->p.hit);
    if (w->p.culled == 0) {
        njTranslate(0, 0.0f, -8.0f, 0.0f);
        model_draw((*((Uint8 *)w + 0x2A) & 2) ? 0x10000 : 0, 0x30007);
    }
    njPopMatrixEx();
}

/* 8C0AB310: the piece's update: its stage event (stage_bar_set); with its hit points run out, it moves its x out by 5
   from the middle, grows its z by 2.5, bursts (kill_fx_b, a sound) and ends; else its step runs (ends the piece when it
   says so), and while it is above 37.5 it is probed by its area */
void boss2_far_update(void *work)
{
    Boss2Far *w = work;

    stage_bar_set(&w->p.hit);
    if (*(Uint16 *)((Uint8 *)w + 0x30) == 0) {
        if (w->p.pos.x > 0.0f) {
            w->p.pos.x = w->p.pos.x - 5.0f;
        } else {
            w->p.pos.x = w->p.pos.x + 5.0f;
        }
        w->p.pos.z = w->p.pos.z + 2.5f;
        kill_fx_b(0, (Uint8 *)&w->p.hit, &w->p.pos, &w->p.vel, 0.625f, 10);
        snd_shot_play(&w->p.pos, 6);
        task_end(w);
        return;
    }
    if (w->step(w) != 0) {
        task_end(w);
        return;
    }
    if (w->p.pos.y < 37.5f) {
        area_add(&w->p.pos.x, (Area *)&w->box);
    }
}

/* 8C0AB3E0: makes a far piece (task boss2_far_update, draw boss2_far_draw, work 0xD4 + extra, list 1) from the spec: its
   state and frame at 0, its common part (part_make, 20), its hit marker (at 37.5), its area (box_init, four points), its
   room pointer. Returns it (0 when there is no room) */
Boss2Far *boss2_far_make(Sint32 *spec, Uint32 extra)
{
    Boss2Far *w = task_create(boss2_far_update, boss2_far_draw, 0xD4 + extra, 1);

    if (w == 0) {
        return 0;
    }
    w->state = 0;
    w->frame = 0.0f;
    w->unk_70 = 0.0f;
    part_make((Uint8 *)w, spec, 20, 0, 0x8C0E8AB8);
    hit_marker_make(w, (Uint8 *)w + 0x8C, (Uint8 *)w + 0x28, (Uint8 *)w + 8, 37.5f);
    box_init(&w->box, (Float *)0x8C0E8AE0, 4);
    w->extra = (Uint8 *)w + 0xD4;
    return w;
}
