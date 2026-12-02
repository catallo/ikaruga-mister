/* fig8_fan.c: the fans of the figure-eight controller: a model task each, its hit object, its step run at its make */
#include "sdk.h"
#include "model.h"
#include "object.h"
#include "ikmath.h"
#include "sound.h"
#include "sprite.h"
#include "motion.h"
#include "kill_burst.h"
#include "camera.h"
#include "start.h"
#include "task.h"
#include "fig8_fan.h"

extern Uint32 DAT_8c114608[3];               /* the velocity of a fan's burst when its controller has ended */
extern Uint32 DAT_8c114614[3];               /* the fan's origin (point_to_field of it is its place) */
extern Uint32 DAT_8c114660[];                /* the hit object's parts (the same for both bounds) */
extern Uint8 DAT_8c174e18;                   /* the stage's setting: 0, 1 or 2 */
extern Float rand_f(void);                   /* 8C07954C: a random number from -1 to 1 */

/* 8C0C9438: a fan's draw: its matrix at its place (z less the camera's distance), turned by its two angles; its model
   (its motion's frame, its nodes); its hit object on side 3; then its sprites by its kind (0 one glow, 1 the other,
   2 both), each at a random scale of 1 to 1.125 on both axes, in a matrix of its own */
void fig8_fan_draw(void *work)
{
    Fig8Fan *f = work;
    NJS_POINT2 scale;

    njPushMatrixEx();
    njTranslate(0, f->place.x, f->place.y, f->place.z - (Float)DAT_8c1e7e90->dist);
    njRotateX(0, 0x4000);
    njRotateY(0, f->ang_y);
    njRotateZ(0, f->spin);
    model_draw_nodes_motion(f->frame, 1, 0x30001, f->nodes, f, f->motion);
    hit_list_add(3, &f->hit);
    njPopMatrixEx();
    njPushMatrixEx();
    njSetMatrix(0, &f->matrix);
    scale.x = scale.y = rand_f() * 0.125f + 1.0f;
    if (f->kind == 0) {
        sprite_draw_here_z(1.001f, 0x1870100, 0x10A02, &scale, 0);
    } else if (f->kind == 1) {
        sprite_draw_here_z(1.001f, 0x1840100, 0x10A02, &scale, 0);
    } else if (f->kind == 2) {
        sprite_draw_here_z(1.001f, 0x1870100, 0x10A02, &scale, 0);
        sprite_draw_here_z(1.001f, 0x1840100, 0x10A02, &scale, 0);
    }
    njPopMatrixEx();
}

/* 8C0C95EC: a fan's update. When its controller's byte 0xB is set it ends: a burst at its place (kill_burst 2.0, flags
   0xC2, the velocity at 8C114608, mask 0xFFFF) and its task ends. Else, while the stage's flag 4 is set, its count
   rises to 4; its step runs: 0 steps its motion by 0.5 and turns its spin 0x200 a frame; otherwise its task ends */
void fig8_fan_update(void *work)
{
    Fig8Fan *f = work;
    NJS_POINT3 vel;

    if (((Uint8 *)f->owner)[0x0B] == 0) {
        if ((((Uint8 *)&stage_state_q)[0x2C] & 4) != 0 && f->unk_15 < 4) {
            f->unk_15 = f->unk_15 + 1;
        }
        if (f->step(f) == 0) {
            motion_step(1, 0x30001, f->motion, &f->frame, 0.5f);
            f->spin = f->spin + 0x200;
        } else {
            task_end(f);
        }
    } else {
        vel = *(NJS_POINT3 *)DAT_8c114608;
        kill_burst(2.0f, 0xC2, &f->place, &vel, 0xFFFF);
        task_end(f);
    }
}

/* 8C0C96BC: a fan's model hook, before its part is drawn: its matrix, its place (point_to_field of the origin), z 0 */
void fig8_fan_before(void *work)
{
    Fig8Fan *f = work;
    Uint32 o[3];

    o[0] = DAT_8c114614[0];
    o[1] = DAT_8c114614[1];
    o[2] = DAT_8c114614[2];
    njGetMatrix(&f->matrix);
    point_to_field((NJS_POINT3 *)o, (NJS_POINT2 *)f->pos);
    f->z = 0.0f;
}

/* 8C0C9700: a fan's end: its model's nodes closed, and its sound port stopped if it has one */
void fig8_fan_end(void *work)
{
    Fig8Fan *f = work;

    model_nodes_close(f->nodes);
    if (f->port != -1) snd_midi_stop(f->port);
}

/* 8C0C9730: makes a fan (task of 0xE4 bytes, list 3): its owner, its hit object, its model (model 3:1) with the hook
   of its before; its side and kind; its step run at once with the fan */
void fig8_fan_make(void *owner, Sint32 (*step)(void *), Uint8 side, Uint8 kind)
{
    Fig8Fan *f = task_create(fig8_fan_update, fig8_fan_draw, 0xE4, 3);

    if (f != 0) {
        f->nodes = model_nodes_open(0x30001);
        f->nodes[5].before = fig8_fan_before;
        ((Task *)f - 1)->end = fig8_fan_end;
        obj_init((HitObj *)&f->hit, 0x35, 1, 1, (HitPart *)DAT_8c114660, (HitPart *)DAT_8c114660);
        f->hit.kind |= 2;
        f->owner = owner;
        f->state = 0;
        f->side = side;
        f->port = -1;
        f->kind = kind;
        f->motion = 0;
        f->frame = 0.0f;
        if (DAT_8c174e18 == 0) {
            f->unk_15 = 4;
        } else if (DAT_8c174e18 == 1) {
            f->unk_15 = 2;
        } else if (DAT_8c174e18 == 2) {
            f->unk_15 = 0;
        }
        f->step = step;
        step(f);
    }
}
