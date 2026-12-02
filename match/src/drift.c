/* drift.c: a drifting part (drift.h): made by drift_make (task 8C0C398C, its draw drift_draw, list 3), launched from a point
   by drift_launch, which sends it along a curve (drift_launch_step) to its place. */
#include "sdk.h"
#include "task.h"
#include "body.h"
#include "collide.h"
#include "obj_draw.h"
#include "sprite.h"
#include "script.h"
#include "sound.h"
#include "drift.h"
#include "motion.h"
#include "spray.h"
#include "bolt.h"
#include "seeker.h"
#include "piece_fx.h"
#include "spin_fx.h"
#include "follow_fx.h"
#include "stage_bar.h"

extern Sint32 rand16(void);                    /* 8C079530 */
extern Sint32 g_frame_run;                     /* 8C174E04: frames of tasks run by game_frame */
extern Float DAT_8c0f7928[12];                 /* 8C0F7928: the four points the update turns */
extern Float DAT_8c0f7958[2];                  /* 8C0F7958: the follow sprite's scale */
extern Float rand_f(void);                     /* 8C07954C: -1 to 1 */
extern NJS_VECTOR DAT_8c0f7910;                /* 8C0F7910: the draw's first place (x, y, z) */
extern NJS_VECTOR DAT_8c0f791c;                /* 8C0F791C: the draw's second place */
extern Uint8 DAT_8c0f79b0[];                   /* 8C0F79B0: a drift's part spec */

/* 8C0C398C: a drift's update: its stage event (stage_bar_set); at no hit points left it bursts (kill_fx_b, a sound) and
   ends; else its step runs (ends it when it says so), and four points are turned from the table at its place (shifted by
   a random quarter in y, turned by its Z angle: pts). Then by its hold: 0 settles its motion (2 and 4 back one, the
   motion 0 when done); 1 plays motions 0 to 2 (2 fires a bolt and a follow at a point every other frame); 2 (every other
   frame) makes spins from its two matrices when their flags are set (their size and alpha rise), and plays motions
   3 (the glows start at frames 16 and 32) and 4 (shots: a seeker and a piece at a point every 32 frames, count of
   them, left to right by bit 5 of tick). Then its motion steps (result in unk_6b: the motion is done) */
void drift_update(void *work)
{
    Drift *d = work;
    Float grow[2];
    NJS_POINT3 *pt;
    Sint32 ang;
    Sint32 ra, rb;
    Uint32 fl;

    stage_bar_set(d->hit);
    if (((HitObj *)d->hit)->hp == 0) {
        kill_fx_b(0, d->hit, &d->pos, (NJS_POINT3 *)&d->vx, 0.575f, 20);
        snd_shot_play(&d->pos, 13);
        task_end(d);
        return;
    }
    if (d->step(d) != 0) {
        task_end(d);
        return;
    }
    njPushMatrixEx();
    njTranslateEx((NJS_VECTOR *)&d->pos);
    njTranslate(0, rand_f() * 0.25f, 0.0f, 0.0f);
    njRotateZ(0, d->turn_y);
    njCalcPointEx((NJS_VECTOR *)&DAT_8c0f7928[0], (NJS_VECTOR *)&d->pts[0]);
    njCalcPointEx((NJS_VECTOR *)&DAT_8c0f7928[3], (NJS_VECTOR *)&d->pts[1]);
    njCalcPointEx((NJS_VECTOR *)&DAT_8c0f7928[6], (NJS_VECTOR *)&d->pts[2]);
    njCalcPointEx((NJS_VECTOR *)&DAT_8c0f7928[9], (NJS_VECTOR *)&d->pts[3]);
    njPopMatrixEx();
    switch (d->flag_74) {
    case 0:
        if (d->phase != 0) {
            if (d->phase == 2 || d->phase == 4) {
                d->phase = d->phase - 1;
                d->scale = motion_last(0x20003, d->phase);
                d->made = 2;
            } else if (d->unk_6b[0] != 0) {
                d->phase = 0;
                d->scale = 0.0f;
                d->made = 1;
            }
        }
        break;
    case 1:
        if (d->phase == 2) {
            if ((d->unk_75 & 1) == 0) {
                grow[0] = DAT_8c0f7958[0];
                grow[1] = DAT_8c0f7958[1];
                pt = &d->pts[(d->unk_75 & 2) >> 1];
                bolt_aim_c(1.75f, (d->hit[2] & 1) == 0 ? 0x22 : 0x11, pt, d->turn_y);
                follow_create(0, ((d->hit[2] & 1) == 0 ? 4 : 7) << 16 | 0x1800000, d, (Float *)pt, grow, d->turn_y);
            }
            d->unk_75 = d->unk_75 + 1;
        } else if (d->phase == 1) {
            if (d->unk_6b[0] != 0) {
                d->unk_75 = 0;
                d->phase = 2;
                d->scale = 0.0f;
                d->made = 1;
            }
        } else {
            d->phase = 1;
            d->scale = 0.0f;
            d->made = 0;
        }
        break;
    case 2:
        if ((g_frame_run & 1) != 0 && (d->unk_6b[1] != 0 || d->unk_6b[2] != 0)) {
            fl = 0;
            if ((d->hit[2] & 2) != 0) {
                fl = fl | 2;
            }
            ra = (rand16() & 0x1FFF) - 0x1000;
            rb = (rand16() & 0x1FFF) + 0x7000;
            if (d->flag_76 > 1) {
                if (d->unk_6b[3] != 0) {
                    d->unk_6b[3] = 0;
                }
                if (d->unk_6b[4] != 0) {
                    d->unk_6b[4] = 0;
                }
            }
            if (d->unk_6b[1] != 0 && d->unk_6b[3] == 0) {
                spin_create(fl, 8.25f, 0.014f, 0.045f, d, &d->unk_6b[3], d->matrix_a, ra, rb);
                d->glow_a = d->glow_a + 0.05f;
                if (d->alpha != 0xFF) {
                    d->alpha = d->alpha + 15;
                }
            }
            if (d->unk_6b[2] != 0 && d->unk_6b[4] == 0) {
                spin_create(fl, 8.25f, 0.014f, 0.045f, d, &d->unk_6b[4], d->matrix_b, ra, rb);
                d->glow_b = d->glow_b + 0.05f;
                if (d->alpha_b != 0xFF) {
                    d->alpha_b = d->alpha_b + 15;
                }
            }
        }
        if (d->phase == 4) {
            if (d->flag_76 != 0) {
                if ((d->unk_75 & 0x1F) == 0) {
                    if ((d->unk_75 & 0x20) == 0) {
                        d->unk_6b[4] = 1;
                        d->glow_b = 0.0f;
                        d->alpha_b = 0;
                        ang = d->turn_y + 0x800;
                    } else {
                        d->unk_6b[3] = 1;
                        d->glow_a = 0.0f;
                        d->alpha = 0;
                        ang = d->turn_y - 0x800;
                    }
                    pt = &d->pts[(d->unk_75 & 0x20) == 0 ? 3 : 2];
                    seeker_create_a(1.0f, (d->hit[2] & 1) == 0, pt, ang);
                    grow[0] = 0.75f;
                    grow[1] = 0.75f;
                    piece_create(0.0f, (d->hit[2] & 1) == 0 ? 4 : 0, d, pt, grow, d->turn_y);
                    d->flag_76 = d->flag_76 - 1;
                }
                d->unk_75 = d->unk_75 + 1;
            }
        } else if (d->phase == 3) {
            if (16.0f <= d->scale) {
                d->unk_6b[2] = 1;
            }
            if (32.0f <= d->scale) {
                d->unk_6b[1] = 1;
            }
            if (d->unk_6b[0] != 0) {
                d->unk_75 = 0xF0;
                d->phase = 4;
                d->scale = 0.0f;
                d->made = 1;
            }
        } else {
            d->phase = 3;
            d->scale = 0.0f;
            d->made = 0;
        }
        break;
    }
    d->unk_6b[0] = motion_step(d->made, 0x20003, d->phase, &d->scale, 0.5f);
}

/* 8C0C3F8C: makes a drift (task 8C0C398C, its draw 8C0C3738, list 3, work 0x13C + extra) with its part made from the
   owner (part_make, spec 8C0F79B0): its state 0, its made byte 1, its velocity and unk_18 0, its scale, glows and alphas
   0, its phase 0, and its track at its extra (+0x13C, the room past the work). Returns it, or 0 */
Drift *drift_make(Uint8 *owner, Sint32 extra)
{
    Drift *d = task_create(drift_update, drift_draw, extra + 0x13C, 3);

    if (d != 0) {
        d->state = 0;
        part_make((Uint8 *)d, (Sint32 *)owner, 0x14, (Sint32)DAT_8c0f79b0, (Sint32)DAT_8c0f79b0);
        d->unk_18 = 0.0f;
        d->vy = 0.0f;
        d->vx = 0.0f;
        d->unk_6b[0] = 0;
        d->unk_6b[1] = 0;
        d->unk_6b[2] = 0;
        d->unk_6b[3] = 0;
        d->unk_6b[4] = 0;
        d->glow_b = 0.0f;
        d->glow_a = 0.0f;
        d->alpha_b = 0;
        d->alpha = 0;
        d->scale = 0.0f;
        d->phase = 0;
        d->flag_74 = 0;
        d->unk_75 = 0;
        d->made = 1;
        d->track = (DriftTrack *)((Uint8 *)d + 0x13C);
    }
    return d;
}

/* 8C0C3738: a drift's draw: its model in the place (x, y, and z less the camera's distance) with its angles, its visible
   byte (the model's result; a hidden one goes in list 3's hit list); then two glows (size from their floats, with a
   random swell) in its matrices, the colour by its flag 1 and the alpha byte in draw_color_a */
void drift_draw(void *work)
{
    Drift *d = work;
    NJS_VECTOR va, vb;
    NJS_POINT2 scale;
    Uint32 colour;
    Float s;

    njPushMatrixEx();
    njTranslate(0, d->pos.x, d->pos.y, d->pos.z - (Float)DAT_8c1e7e90->dist);
    njRotateX(0, 0x4000);
    njRotateY(0, d->turn_y);
    njRotateZ(0, d->spin);
    d->visible = (Uint8)obj_model_draw_motion(d->scale, 0x8000001, 0x20003, (DrawObj *)d->hit, d->phase);
    if (d->visible == 0) {
        hit_list_add(3, (HitObj *)d->hit);
    }
    va = DAT_8c0f7910;
    vb = DAT_8c0f791c;
    colour = (d->hit[2] & 1) ? 0x8d0000 : 0x840000;
    njPushMatrixEx();
    njTranslateEx(&va);
    njRotateY(0, 0xfffff800);
    njGetMatrix((NJS_MATRIX *)d->matrix_a);
    if (d->glow_a > 0.0f) {
        s = rand_f();
        scale.x = d->glow_a * (s * 0.125f + 1.0f);
        *((Uint8 *)&draw_color_a + 3) = d->alpha;
        scale.y = scale.x;
        sprite_draw_here_z(1.001f, colour | 0x21000000, 0x10A02, &scale, 0);
    }
    njPopMatrixEx();
    njPushMatrixEx();
    njTranslateEx(&vb);
    njRotateY(0, 0x800);
    njGetMatrix((NJS_MATRIX *)d->matrix_b);
    if (d->glow_b > 0.0f) {
        s = rand_f();
        scale.x = d->glow_b * (s * 0.125f + 1.0f);
        *((Uint8 *)&draw_color_a + 3) = d->alpha_b;
        scale.y = scale.x;
        sprite_draw_here_z(1.001f, colour | 0x21000000, 0x10A02, &scale, 0);
    }
    njPopMatrixEx();
    njPopMatrixEx();
}

/* 8C0C4200: launches a drift from the point src (its x, y and z at +0x18, +0x1C, +0x20): a drift of 0x28 extra made from
   it (drift_make), its step drift_launch_step, its track: the start is its place and the end the point, turning the
   way away from the middle (+0xFFFE0000 when its x is above 0, else 0x20000); the launch sound (0x101) at its place.
   Returns it, or 0 */
Drift *drift_launch(Uint8 *from)
{
    Drift *d = drift_make(from, 0x28);

    if (d != 0) {
        DriftTrack *t = d->track;

        d->step = drift_launch_step;
        d->vx = 0.0f;
        d->vy = 0.0f;
        d->unk_18 = 0.0f;
        t->sweep = (d->pos.x > 0.0f) ? 0xFFFE0000 : 0x20000;
        t->n = 0;
        t->angle = 0;
        t->x0 = d->pos.x;
        t->y0 = d->pos.y;
        t->z0 = d->pos.z;
        t->x1 = *(Float *)(from + 0x18);
        t->y1 = *(Float *)(from + 0x1C);
        t->z1 = *(Float *)(from + 0x20);
        snd_midi_play((NJS_POINT3 *)&d->pos, 0x101);
    }
    return d;
}

/* 8C0C405C: a drift's step, from its update: state 0 turns the curve from its start to its end by the angle (its
   x, y and z, and the spin); at the top of the curve (angle 0x2000) its flags go to 2; past the curve it stops there
   and goes to state 1. State 1 waits until its flag clears, then goes to 2. State 2 counts frames after 45; then it
   returns 1 (the drift is done) once it is not visible, else it drifts on, its step turned by its spin. Every frame its
   place goes on by its step. Returns 1 when the drift is done, else 0 */
Sint32 drift_launch_step(void *work)
{
    Drift *d = work;
    DriftTrack *t = d->track;
    Uint16 n;
    Float s, c;

    if (d->state == 0) {
        t->angle = t->angle + 0x100;
        if (t->angle == 0x2000) {
            d->flag_74 = 2;
            d->flag_76 = 2;
        }
        if (t->angle < 0x4000) {
            s = njSin(t->angle);
            d->pos.x = s * t->x1 + t->x0 * (1.0f - s);
            d->pos.y = s * t->y1 + t->y0 * (1.0f - s);
            d->spin = (Sint32)((Float)t->sweep * s);
            c = njCos(t->angle);
            d->pos.z = t->z1 * (1.0f - c) + t->z0 * c;
        } else {
            d->pos.x = t->x1;
            d->pos.y = t->y1;
            d->pos.z = t->z1;
            d->spin = 0;
            d->state = d->state + 1;
        }
    } else if (d->state == 1) {
        if (d->flag_76 == 0) {
            t->n = 0;
            d->flag_74 = 0;
            d->state = d->state + 1;
        }
    } else if (d->state == 2) {
        n = t->n;
        t->n = n + 1;
        if (n > 0x2D) {
            if (d->visible != 0) {
                return 1;
            }
            if (d->pos.x <= 0.0f) {
                d->vx = d->vx - 0.025f;
            } else {
                d->vx = d->vx + 0.025f;
            }
            d->spin = (Sint32)(d->vx * 2048.0f + (Float)d->spin);
        }
    }
    d->pos.x = d->pos.x + d->vx;
    d->pos.y = d->pos.y + d->vy;
    return 0;
}
