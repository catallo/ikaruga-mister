/* fig8_update.c: the figure-eight controller's update (task 8C0C7EB4, work 0x4608; work is Fig8Ctl, fig8_ctl.h, whose
   fields past +0x158 and a few smaller ones are still padding there, so they are read at their offsets here). */
#include "sdk.h"
#include "model.h"
#include "motion.h"
#include "ikmath.h"
#include "sound.h"
#include "bullet.h"
#include "result.h"
#include "boss_blast.h"
#include "player_update.h"
#include "script.h"
#include "fig8_spark.h"
#include "fig8_ctl.h"
#include "fig8_update.h"

#define BY(w, o) (*(Uint8 *)((Uint8 *)(w) + (o)))
#define SB(w, o) (*(Sint8 *)((Uint8 *)(w) + (o)))
#define HW(w, o) (*(Uint16 *)((Uint8 *)(w) + (o)))
#define WD(w, o) (*(Sint32 *)((Uint8 *)(w) + (o)))
#define FL(w, o) (*(Float *)((Uint8 *)(w) + (o)))

extern Uint8 DAT_8c174e18;                  /* 8C174E18: the difficulty (0 to 2) */
extern Uint32 rand16(void);                 /* 8C079530 */
extern Float rand_f(void);                  /* 8C07954C */
extern void players_dec_26(void);           /* 8C08260C */
extern void stage_bar_set(void *ev);        /* 8C08FF98 */
extern void stage_objs_a(void);             /* 8C0C509C */
extern void stage_objs_b(void);             /* 8C0C510C */
extern void wave_burst_make(Uint8 *p, Uint8 flag);  /* 8C0C5930 */
extern void shape_matrix_584(void *shape);  /* 8C0C5284 */
extern void shape_matrix_5c4(void *shape);  /* 8C0C5298 */
extern Uint32 loop_wrap_step(Float speed, Uint8 flags, Sint32 kind, Float *pos);   /* 8C0C5058 */
extern void fig8_step(void *w);             /* 8C0C66FC */
extern void FUN_8c0c6bac(void *w);          /* 8C0C6BAC: the controller's step in its last fight phase */
extern void boss_timer_create(void *owner, Uint8 *start, Uint8 *end, Uint16 count);

/* the offsets the struct leaves as padding */
#define PORT(w) SB(w, 0x02)                 /* a sound port (snd_shot_play), -1 none */
#define FLAG_0B(w) BY(w, 0x0B)
#define SIDE(w) BY(w, 0x158)                /* the side to fire from next */
#define COUNT(w) HW(w, 0x15A)
#define GAP(w) HW(w, 0x15C)
#define MARK_13A(w) BY(w, 0x13A)
#define MARK_13B(w) BY(w, 0x13B)
#define SAVE_X(w) FL(w, 0x190)
#define SAVE_Y(w) FL(w, 0x194)
#define SAVE_Z(w) FL(w, 0x198)
#define MDONE(w) BY(w, 0x19C)               /* the model's motion has ended */
#define MFLAGS(w) BY(w, 0x19D)
#define MSTEP(w) FL(w, 0x1A4)
#define ARM_STATE(w) BY(w, 0x1A8)
#define LOOP_FLAGS(w) BY(w, 0x1A9)
#define LOOP_KIND(w) BY(w, 0x1AA)
#define LOOP_DONE(w) BY(w, 0x1AB)
#define LOOP_POS(w) FL(w, 0x1AC)
#define LOOP_SPEED(w) FL(w, 0x1B0)

/* 8C0C7148: the controller's update. The hit objects of what is still there are listed to the stage; then by phase:
   0 its settings (and on into 1: 30 frames); 2 the four arms are blown one by one as their hit points run out, the
   bolt-ring step; 3 it comes in on the cosine; 5 the two sides likewise with sparks; 6, 7 its model's parts come off
   and the shape starts; 8 the last fight; 9 the end sounds and the ships held; 10 the blast bursts and its pieces
   (phase 10 is the last: a phase past it does nothing). Then the stage's level, and the model's motion and the
   arms' loop are stepped */
void fig8_update(void *work)
{
    Fig8Ctl *w = work;
    Sint32 i;
    Float f;
    NJS_POINT3 p, v;
    NJS_POINT3 q, vz;
    Uint8 k;
    Uint32 a, flags, spin;
    Float sz;

    if (w->show_07 != 0) {
        if (w->done[0] == 0) stage_bar_set(&w->obj[0]);
        if (w->done[1] == 0) stage_bar_set(&w->obj[1]);
        if (w->done[2] == 0) stage_bar_set(&w->obj[2]);
        if (w->done[3] == 0) stage_bar_set(&w->obj[3]);
    }
    if (w->show_09 != 0) {
        if (w->side_done[0] == 0) stage_bar_set(&w->obj[5]);
        if (w->side_done[1] == 0) stage_bar_set(&w->obj[6]);
    }
    if (w->show_0a != 0) {
        stage_bar_set(&w->obj[8]);
    }
    switch (w->phase) {
    case 0:
        w->flag_04 = 0;
        w->flag_05 = 0;
        boss_timer_create(w, &w->flag_04, &w->flag_05, 0x50);
        w->state = 0;
        FLAG_0B(w) = 0;
        w->timer = 0;
        w->show_06 = 1;
        w->show_07 = 1;
        w->done[3] = 0;
        w->done[2] = 0;
        w->done[1] = 0;
        w->done[0] = 0;
        w->show_08 = 1;
        w->side_done[1] = 0;
        w->side_done[0] = 0;
        if (DAT_8c174e18 == 0) {
            w->level = 4;
        } else if (DAT_8c174e18 == 1) {
            w->level = 2;
        } else if (DAT_8c174e18 == 2) {
            w->level = 0;
        }
        w->phase++;
    case 1:
        w->timer++;
        if (w->timer > 30) {
            w->angle = 0;
            w->speed = 0.0f;
            w->pick = 0;
            w->pick_wait = 0;
            w->phase++;
        }
        break;
    case 2:
        if ((Uint8)(w->done[0] + w->done[1] + w->done[2] + w->done[3]) == 4 || w->flag_05 != 0) {
            w->flag_05 = 1;
            FLAG_0B(w) = 1;
            w->phase++;
        } else {
            for (i = 0; i < 4; i++) {
                if (w->done[i] == 0 && w->obj[i].hp == 0) {
                    p.x = w->arm[i][0];
                    p.y = w->arm[i][1];
                    p.z = w->arm[i][2] + 12.5f;
                    vz.x = 0.0f;
                    vz.y = 0.0f;
                    vz.z = 0.0f;
                    bullet_burst_b(&p, &vz, 8, 1.5f, 1.5f);
                    snd_shot_play(&p, 13);
                    w->done[i] = 1;
                    w->obj[i].hp = 1;
                    w->obj[i].kind |= 0x82;
                }
            }
            fig8_ring_step(w);
        }
        break;
    case 3:
        stage_objs_a();
        stage_state_q.flags[6] |= 2;
        w->flag_04 = 0;
        w->flag_05 = 0;
        w->nodes[1].before = 0;
        w->nodes[1].object->model = 0;
        w->show_06 = 0;
        w->show_07 = 0;
        w->x = 0.0f;
        wave_burst_make((Uint8 *)w, 0);
        snd_shot_play(0, 13);
        w->state = 0;
        FLAG_0B(w) = 0;
        SIDE(w) = 0;
        COUNT(w) = 0;
        w->show_09 = 1;
        w->speed = 0.0f;
        w->angle = 0;
        SAVE_X(w) = w->x;
        SAVE_Y(w) = w->y;
        SAVE_Z(w) = w->z;
        w->phase++;
    case 4:
        w->angle += 0x80;
        if (w->angle < 0x8000) {
            f = njCos(w->angle) * 0.5f + 0.5f;
            w->y = SAVE_Y(w) * f + (1.0f - f) * 35.0f;
            w->z = (1.0f - f) * -3.5f + SAVE_Z(w) * f;
        } else {
            w->y = 35.0f;
            w->z = -3.5f;
            w->angle = 0;
            FL(w, 0x34) = 0.0f;
            FL(w, 0x30) = 0.0f;
            FL(w, 0x2C) = 0.0f;
            GAP(w) = 0x100;
            boss_timer_create(w, &w->flag_04, &w->flag_05, 0x50);
            MARK_13B(w) = 0;
            w->phase++;
        }
        break;
    case 5:
        MARK_13A(w) = 0;
        k = MARK_13B(w);
        if (k != 0) {
            Uint8 s = k - 1;
            Sint32 ang;

            if (s == 0) {
                ang = 0x6000;
            } else {
                ang = 0xA000;
            }
            fig8_spark_make(w, (k == 1) | 0x80, w->side_pt[s], ang, 0.125f, 0.625f);
            MARK_13B(w) = 0;
        }
        if ((Uint8)(w->side_done[0] + w->side_done[1]) == 2 || w->flag_05 != 0) {
            w->flag_05 = 1;
            FLAG_0B(w) = 1;
            w->phase++;
        } else {
            for (i = 0; i < 2; i++) {
                if (w->side_done[i] == 0 && w->obj[5 + i].hp == 0) {
                    p.x = w->side_pt[i][0];
                    p.y = w->side_pt[i][1];
                    p.z = w->side_pt[i][2] + 12.5f;
                    vz.x = 0.0f;
                    vz.y = 0.0f;
                    vz.z = 0.0f;
                    bullet_burst_b(&p, &vz, 8, 1.5f, 1.5f);
                    snd_shot_play(&p, 13);
                    stage_state_q.flags[6] |= 2;
                    MARK_13A(w) = 1;
                    MARK_13B(w) = i + 1;
                    SIDE(w) = i ^ 1;
                    COUNT(w) = GAP(w) - 1;
                    w->side_done[i] = 1;
                    w->nodes[3 + i].object->model = 0;
                    w->obj[5 + i].hp = 1;
                    w->obj[5 + i].kind |= 0x82;
                }
            }
            fig8_step(w);
        }
        break;
    case 6:
        stage_objs_b();
        stage_state_q.flags[6] |= 2;
        MARK_13A(w) = 1;
        w->x = 0.0f;
        w->flag_04 = 0;
        w->flag_05 = 0;
        w->show_08 = 0;
        w->nodes[2].object->model = 0;
        w->nodes[3].before = 0;
        w->nodes[3].object->model = 0;
        w->nodes[4].before = 0;
        w->nodes[4].object->model = 0;
        w->show_09 = 0;
        w->nodes[20].before = (void (*)(void *))shape_matrix_584;
        w->nodes[21].before = (void (*)(void *))shape_matrix_5c4;
        wave_burst_make((Uint8 *)w, 0);
        snd_shot_play(0, 13);
        MSTEP(w) = 0.25f;
        LOOP_SPEED(w) = 0.25f;
        w->shape_x = 0;
        w->shape_y = 0x8000;
        w->shape_z = 0;
        w->state = 0;
        FLAG_0B(w) = 0;
        w->timer = 0;
        w->show_0a = 1;
        w->angle = 0;
        SAVE_X(w) = w->x;
        SAVE_Y(w) = w->y;
        SAVE_Z(w) = w->z;
        snd_midi_stop(0);
        if (DAT_8c174e18 == 0) {
            w->level = 3;
        } else if (DAT_8c174e18 == 1) {
            w->level = 2;
        } else if (DAT_8c174e18 == 2) {
            w->level = 0;
        }
        w->phase++;
    case 7:
        w->angle += 0x80;
        if (w->angle == 0x400) {
            snd_midi_play_wait(0, 8);
        }
        if (w->angle < 0x8000) {
            f = njCos(w->angle) * 0.5f + 0.5f;
            w->y = SAVE_Y(w) * f + (1.0f - f) * 15.0f;
            w->z = (1.0f - f) * -5.0f + SAVE_Z(w) * f;
        } else if (MDONE(w) != 0) {
            boss_timer_create(w, &w->flag_04, &w->flag_05, 0x50);
            MFLAGS(w) = 1;
            w->motion = 1;
            w->frame = 0.0f;
            w->y = 15.0f;
            w->z = -5.0f;
            w->angle = 0;
            FL(w, 0x17C) = 0.0f;
            w->phase++;
        }
        break;
    case 8:
        if (w->flag_05 != 0) {
            w->phase++;
        } else if (w->obj[8].hp == 0) {
            w->flag_05 = 1;
            bonus_keep_set(1);
            w->phase++;
        } else {
            FUN_8c0c6bac(w);
        }
        break;
    case 9:
        FLAG_0B(w) = 1;
        wave_burst_make((Uint8 *)w, 1);
        snd_midi_play(0, 19);
        if (PORT(w) != -1) {
            snd_shot_stop(PORT(w));
            PORT(w) = -1;
        }
        w->obj[8].flag = 0;
        players_dec_26();
        stage_state_q.flags[6] |= 2;
        ships_q[0]->flags1 |= 0x40;
        ships_q[1]->flags1 |= 0x40;
        LOOP_POS(w) = 0.0f;
        LOOP_KIND(w) = 2;
        LOOP_FLAGS(w) = 0;
        LOOP_SPEED(w) = 0.5f;
        w->timer = 0;
        w->phase++;
    case 10:
        if (w->timer < 300 && (w->timer & 1) == 0) {
            a = rand16();
            polar_point(12.5f, a, &q);
            p.x = q.x + w->x;
            p.y = q.y + w->y;
            p.z = w->z + 12.5f;
            polar_point((Float)w->timer * 0.00025f, a, &v);
            v.z = 1.25f;
            flags = 0x22;
            if ((w->timer & 2) != 0) {
                flags = 0xA2;
            }
            f = rand_f();
            a = rand16();
            spin = (rand16() & 0x1FF) + 0xFFFFFF00;
            sz = ((Float)(360 - w->timer) * 0.0045f + 0.5f) * (f * 0.25f + 1.0f);
            bullet_create(flags, &p, &v, a, spin, 0.0f, 0.95f, sz);
        }
        w->turn_x += 0x40;
        w->turn_y += 0x50;
        w->turn_z += 0x60;
        w->x = w->x * 0.995f;
        w->y = w->y * 0.995f;
        w->z = w->z - 0.25f;
        if (w->timer++ == 0xB4) {
            boss_blast_create(w, &w->matrix_244, 1.5f);
        }
        break;
    }
    if ((stage_state_q.flags[6] & 4) != 0 && w->level < 4) {
        w->level++;
    }
    MDONE(w) = motion_step(MFLAGS(w), 0x30000, w->motion, &w->frame, MSTEP(w));
    LOOP_DONE(w) = loop_wrap_step(LOOP_SPEED(w), LOOP_FLAGS(w), LOOP_KIND(w), &LOOP_POS(w));
    if (ARM_STATE(w) == 0) {
        if (LOOP_DONE(w) != 0) {
            LOOP_POS(w) = 0.0f;
            LOOP_SPEED(w) = 1.0f;
            LOOP_KIND(w) = 1;
            LOOP_FLAGS(w) = 1;
            ARM_STATE(w)++;
        }
    }
}
