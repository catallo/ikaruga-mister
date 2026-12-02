/* pulse_arm.c: the pulsing arms (pulse_arm.h). An arm is made from its spec (the arm's update is pulse_arm_update, which calls the step): the step waits a while (state 0), then turns (state 1: its depth and Z angle swing with the
   angle, 0x200 a frame up to 0x8000), or is pushed in x (state 2) and slows; it ends when its model is culled. The draw
   shows the model at its place, with two flashes at its matrices, each sized by its size and a random 1/8 pulse. */
#include "sdk.h"
#include "task.h"
#include "sprite.h"
#include "collide.h"
#include "body.h"
#include "camera.h"
#include "motion.h"
#include "sound.h"
#include "spray.h"
#include "bolt.h"
#include "seeker.h"
#include "piece_fx.h"
#include "spin_fx.h"
#include "follow_fx.h"
#include "stage_bar.h"
#include "pulse_arm.h"

extern Uint32 draw_color_a;                  /* 8C0DD998: the colour the sprites are drawn in; its byte 3 is the alpha */
extern Sint32 rand16(void);                  /* 8C079530 */
extern Sint32 g_frame_run;                   /* 8C174E04: frames of tasks run by game_frame */
extern Float DAT_8c0f6c24[12];               /* 8C0F6C24: the four points the update turns */
extern Float DAT_8c0f6c54[2];                /* 8C0F6C54: the follow sprite's scale */
extern Float rand_f(void);                   /* 8C07954C */
extern Float DAT_8c0f6c0c[6];                /* 8C0F6C0C: the two flash offsets (vectors of 3) */
extern Sint32 DAT_8c0f6cac[];                /* 8C0F6CAC: the part table the arm's part is made from */
extern Sint32 obj_model_draw_motion(Float frame, Uint32 flags, Uint32 bits, void *obj, Sint32 motion);  /* 8C090118 */

/* 8C0BF070: an arm's draw: its model at its place (rot X 90 degrees, rot Y and Z from the arm), the model's result in
   its byte 0 (culled: nothing more); if it is not culled, its hit object is in side 3's hit list; then two flash
   sprites at its two matrices (each with its size, its alpha byte in draw_color_a, drawn when its size is above 0) */
void pulse_arm_draw(void *work)
{
    PulseArm *a = work;
    Float vec1[3];
    Float vec2[3];
    NJS_POINT2 sc;
    Float size;
    Uint32 flags;

    njPushMatrixEx();
    njTranslate(0, a->pos.x, a->pos.y, a->pos.z - (Float)*(Sint32 *)((Uint8 *)DAT_8c1e7e90 + 8));
    njRotateX(0, 0x4000);
    njRotateY(0, a->rot_y);
    njRotateZ(0, a->rot_z);
    a->dead = (Uint8)obj_model_draw_motion(a->frame, 0x8000001, 0x30000, &a->hit, a->motion);
    if (a->dead == 0) {
        hit_list_add(3, &a->hit);
    }
    vec1[0] = DAT_8c0f6c0c[0];
    vec1[1] = DAT_8c0f6c0c[1];
    vec1[2] = DAT_8c0f6c0c[2];
    vec2[0] = DAT_8c0f6c0c[3];
    vec2[1] = DAT_8c0f6c0c[4];
    vec2[2] = DAT_8c0f6c0c[5];
    if ((a->hit.team & 1) == 0) {
        flags = 0x840000;
    } else {
        flags = 0x8D0000;
    }
    flags = flags | 0x21000000;
    njPushMatrixEx();
    njTranslateEx((NJS_VECTOR *)vec1);
    njRotateY(0, 0xFFFFF800);
    njGetMatrix((NJS_MATRIX *)a->mat_a);
    if (a->size_a > 0.0f) {
        size = a->size_a * (rand_f() * 0.125f + 1.0f);
        ((Uint8 *)&draw_color_a)[3] = a->sprite_a;
        sc.x = size;
        sc.y = size;
        sprite_draw_here_z(1.00100004673f, flags, 0x10A02, &sc, 0);
    }
    njPopMatrixEx();
    njPushMatrixEx();
    njTranslateEx((NJS_VECTOR *)vec2);
    njRotateY(0, 0x800);
    njGetMatrix((NJS_MATRIX *)a->mat_b);
    if (a->size_b > 0.0f) {
        size = a->size_b * (rand_f() * 0.125f + 1.0f);
        ((Uint8 *)&draw_color_a)[3] = a->sprite_b;
        sc.x = size;
        sc.y = size;
        sprite_draw_here_z(1.00100004673f, flags, 0x10A02, &sc, 0);
    }
    njPopMatrixEx();
    njPopMatrixEx();
}

/* 8C0BF9A8: an arm's step: state 0 counts its timer down and then ends its wait (hold 1; or hold 2 and the shrink
   counter 4 when the spec's side is set), keeping its depth; state 1 turns its angle by 0x200 a frame: its depth
   swings from the kept depth and its Z angle from the amplitude, and at 0x8000 the depth and Z angle are 0; state 2
   (when side is set) slows its speed (or pushes it in x, adding its Z angle) and ends when its model is culled.
   Every state then moves it by its speed. Returns 1 when the arm has ended */
Sint32 pulse_arm_step(void *work)
{
    PulseArm *a = work;
    PulseExtra *e = a->extra;

    if (a->state == 0) {
        e->timer = e->timer - 1;
        if (e->timer == 0) {
            if (e->side == 0) {
                a->hold = 1;
            } else {
                a->count = 4;
                a->hold = 2;
            }
            e->z = a->pos.z;
            e->angle = 0;
            a->state = a->state + 1;
        }
    } else if (a->state == 1) {
        e->angle = e->angle + 0x200;
        a->vel.x = a->vel.x + e->step;
        if (e->angle < 0x8000) {
            a->pos.z = (njCos(e->angle) * 0.5f + 0.5f) * e->z;
            a->rot_z = (Sint32)(e->amp * (1.0f - njSin(e->angle >> 1)));
        } else {
            a->pos.z = 0.0f;
            a->rot_z = 0;
            if (e->side != 0) {
                e->unk_02 = 0;
            }
            a->state = a->state + 1;
        }
    } else if (a->state == 2) {
        if (e->side != 0) {
            if (a->count == 0) {
                a->hold = 0;
                a->vel.x = a->vel.x - e->step * 0.5f;
                a->rot_z = (Sint32)(a->vel.x * 2048.0f + (Float)a->rot_z);
            } else {
                a->vel.x = a->vel.x * 0.975f;
            }
        }
        if (a->dead != 0) {
            return 1;
        }
    }
    a->pos.x = a->pos.x + a->vel.x;
    a->pos.y = a->pos.y + a->vel.y;
    return 0;
}

/* 8C0BF2C0: an arm's update: its stage event (stage_bar_set); at no hit points left it bursts (kill_fx_b, a sound) and
   ends; else its step runs (ends it when it says so), and four points are turned from the table at its place (shifted by
   a random quarter in y, turned by its Z angle: pts). Then by its hold: 0 settles its motion (2 and 4 back one, the
   motion 0 when done); 1 plays motions 0 to 2 (2 fires a bolt and a follow at a point every other frame); 2 (every other
   frame) makes spins from its two matrices when their flags are set (their size and alpha rise), and plays motions
   3 (the flashes start at frames 16 and 32) and 4 (shots: a seeker and a piece at a point every 32 frames, count of
   them, left to right by bit 5 of tick). Then its motion steps (result in unk_6b: the motion is done) */
void pulse_arm_update(void *work)
{
    PulseArm *a = work;
    Float grow[2];
    Float scale[2];
    NJS_POINT3 *pt;
    Sint32 ang;
    Sint32 ra, rb;
    Uint32 fl;

    stage_bar_set(&a->hit);
    if (a->hit.hp == 0) {
        kill_fx_b(0, (Uint8 *)&a->hit, &a->pos, &a->vel, 0.575f, 20);
        snd_shot_play(&a->pos, 0x108);
        task_end(a);
        return;
    }
    if (a->step(a) != 0) {
        task_end(a);
        return;
    }
    njPushMatrixEx();
    njTranslateEx((NJS_VECTOR *)&a->pos);
    njTranslate(0, rand_f() * 0.25f, 0.0f, 0.0f);
    njRotateZ(0, a->rot_y);
    njCalcPointEx((NJS_VECTOR *)&DAT_8c0f6c24[0], (NJS_VECTOR *)&a->pts[0]);
    njCalcPointEx((NJS_VECTOR *)&DAT_8c0f6c24[3], (NJS_VECTOR *)&a->pts[1]);
    njCalcPointEx((NJS_VECTOR *)&DAT_8c0f6c24[6], (NJS_VECTOR *)&a->pts[2]);
    njCalcPointEx((NJS_VECTOR *)&DAT_8c0f6c24[9], (NJS_VECTOR *)&a->pts[3]);
    njPopMatrixEx();
    switch (a->hold) {
    case 0:
        if (a->motion != 0) {
            if (a->motion == 2 || a->motion == 4) {
                a->motion = a->motion - 1;
                a->frame = motion_last(0x30000, a->motion);
                a->flags = 2;
            } else if (a->unk_6b != 0) {
                a->motion = 0;
                a->frame = 0.0f;
                a->flags = 1;
            }
        }
        break;
    case 1:
        if (a->motion == 2) {
            if ((a->tick & 1) == 0) {
                grow[0] = DAT_8c0f6c54[0];
                grow[1] = DAT_8c0f6c54[1];
                pt = &a->pts[(a->tick & 2) >> 1];
                bolt_aim_c(1.75f, (a->hit.team & 1) == 0 ? 0x22 : 0x11, pt, a->rot_y);
                follow_create(0, ((a->hit.team & 1) == 0 ? 4 : 7) << 16 | 0x1800000, a, (Float *)pt, grow, a->rot_y);
            }
            a->tick = a->tick + 1;
        } else if (a->motion == 1) {
            if (a->unk_6b != 0) {
                a->tick = 0;
                a->motion = 2;
                a->frame = 0.0f;
                a->flags = 1;
            }
        } else {
            a->motion = 1;
            a->frame = 0.0f;
            a->flags = 0;
        }
        break;
    case 2:
        if ((g_frame_run & 1) != 0 && (a->unk_6c[0] != 0 || a->unk_6c[1] != 0)) {
            fl = 0;
            if ((a->hit.team & 2) != 0) {
                fl = fl | 2;
            }
            ra = (rand16() & 0x1FFF) - 0x1000;
            rb = (rand16() & 0x1FFF) + 0x7000;
            if (a->count > 1) {
                if (a->unk_6c[2] != 0) {
                    a->unk_6c[2] = 0;
                }
                if (a->unk_6c[3] != 0) {
                    a->unk_6c[3] = 0;
                }
            }
            if (a->unk_6c[0] != 0 && a->unk_6c[2] == 0) {
                spin_create(fl, 8.25f, 0.014f, 0.045f, a, &a->unk_6c[2], a->mat_a, ra, rb);
                a->size_a = a->size_a + 0.05f;
                if (a->sprite_a != 0xFF) {
                    a->sprite_a = a->sprite_a + 15;
                }
            }
            if (a->unk_6c[1] != 0 && a->unk_6c[3] == 0) {
                spin_create(fl, 8.25f, 0.014f, 0.045f, a, &a->unk_6c[3], a->mat_b, ra, rb);
                a->size_b = a->size_b + 0.05f;
                if (a->sprite_b != 0xFF) {
                    a->sprite_b = a->sprite_b + 15;
                }
            }
        }
        if (a->motion == 4) {
            if (a->count != 0) {
                if ((a->tick & 0x1F) == 0) {
                    if ((a->tick & 0x20) == 0) {
                        a->unk_6c[3] = 1;
                        a->size_b = 0.0f;
                        a->sprite_b = 0;
                        ang = a->rot_y + 0x800;
                    } else {
                        a->unk_6c[2] = 1;
                        a->size_a = 0.0f;
                        a->sprite_a = 0;
                        ang = a->rot_y - 0x800;
                    }
                    pt = &a->pts[(a->tick & 0x20) == 0 ? 3 : 2];
                    seeker_create_a(1.0f, (a->hit.team & 1) == 0, pt, ang);
                    grow[0] = 0.75f;
                    grow[1] = 0.75f;
                    piece_create(0.0f, (a->hit.team & 1) == 0 ? 4 : 0, a, pt, grow, a->rot_y);
                    a->count = a->count - 1;
                    snd_shot_play(pt, 0x107);
                }
                a->tick = a->tick + 1;
            }
        } else if (a->motion == 3) {
            if (16.0f <= a->frame) {
                a->unk_6c[1] = 1;
            }
            if (32.0f <= a->frame) {
                a->unk_6c[0] = 1;
            }
            if (a->unk_6b != 0) {
                a->tick = 0xF0;
                a->motion = 4;
                a->frame = 0.0f;
                a->flags = 1;
            }
        } else {
            a->motion = 3;
            a->frame = 0.0f;
            a->flags = 0;
        }
        break;
    }
    a->unk_6b = motion_step(a->flags, 0x30000, a->motion, &a->frame, 0.5f);
}

/* 8C0BF8D8: makes an arm for a parent (its spec): the task (update pulse_arm_update, draw pulse_arm_draw, list 3, work
   0x13C plus the room), state 0, its part made from the parent (part_make, with the table DAT_8c0f6cac), its speed,
   sizes, flash bytes and angles 0, its flags 1, and its extra at the room past the work; returns the arm or 0 */
PulseArm *pulse_arm_make(void *parent, Uint32 room)
{
    PulseArm *a;

    a = task_create(pulse_arm_update, pulse_arm_draw, room + 0x13C, 3);
    if (a != 0) {
        a->state = 0;
        part_make((Uint8 *)a, parent, 0x14, (Sint32)DAT_8c0f6cac, (Sint32)DAT_8c0f6cac);
        a->vel.x = 0.0f;
        a->vel.y = 0.0f;
        a->vel.z = 0.0f;
        a->unk_6c[0] = 0;
        a->unk_6c[1] = 0;
        a->unk_6c[2] = 0;
        a->unk_6c[3] = 0;
        a->unk_6b = 0;
        a->motion = 0;
        a->flags = 1;
        a->frame = 0.0f;
        a->hold = 0;
        a->tick = 0;
        a->sprite_a = 0;
        a->sprite_b = 0;
        a->size_a = 0.0f;
        a->size_b = 0.0f;
        a->extra = (PulseExtra *)((Uint8 *)a + 0x13C);
    }
    return a;
}
