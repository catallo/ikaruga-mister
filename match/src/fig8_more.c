/* fig8_more.c: the figure-eight controller's shape phase (8C0C6BAC: waves of wisps from the shape) and its make (8C0C7EB4). */
#include "sdk.h"
#include "model.h"
#include "task.h"
#include "object.h"
#include "ikmath.h"
#include "aim.h"
#include "wisp.h"
#include "spark_arc.h"
#include "fig8_fan.h"
#include "fig8_boss.h"
#include "fig8_more.h"

extern Uint16 DAT_8c11448c[5];              /* 8C11448C: the waves' gaps (the least period), by level */
extern Sint32 DAT_8c114498[3];              /* 8C114498: the step limits, by the stage setting */
extern Sint32 DAT_8c1144a4[3];              /* 8C1144A4: the steps taken off, by the stage setting */
extern Uint8 DAT_8c174e18;                  /* 8C174E18: the stage's setting */
extern Uint8 stage_state_q[];               /* 8C1E7D24: the stage's state (byte 0x2C bit 2: the waves tighten) */
extern HitPart DAT_8c1144c0[];              /* 8C1144C0: the controller's hit parts */
extern HitPart DAT_8c1144e8[];              /* 8C1144E8: an arm's parts (first bounds) */
extern HitPart DAT_8c1144f8[];              /* 8C1144F8: an arm's parts (second bounds) */
extern HitPart DAT_8c114518[];              /* 8C114518: the hit parts of the object at +0x444 */
extern HitPart DAT_8c114550[];              /* 8C114550: a side's parts (first bounds) */
extern HitPart DAT_8c114568[];              /* 8C114568: a side's parts (second bounds) */
extern HitPart DAT_8c1145b0[];              /* 8C1145B0: the other side's parts (first bounds) */
extern HitPart DAT_8c1145c8[];              /* 8C1145C8: the other side's parts (second bounds) */
extern HitPart DAT_8c1145f0[];              /* 8C1145F0: the shape's parts (first bounds) */
extern HitPart DAT_8c1145f8[];              /* 8C1145F8: the shape's parts (second bounds) */
extern void FUN_8c0c7148(void *work);       /* 8C0C7148: the controller's update (not named here) */
extern void shape_points_a(Uint8 *shape);   /* 8C0C5190 (shape_pts.c) */
extern void shape_matrix_504(Uint8 *shape); /* 8C0C525C (burst_wave.c) */
extern void shape_matrix_544(Uint8 *shape); /* 8C0C5270 (burst_wave.c) */
extern void spark_piece_make(Uint8 *work, Uint8 wide);  /* 8C0C6B44 (spark_arc.c) */
extern void slot_spread_set(Uint8 *obj);    /* 8C0C5ACC (slot_spread.c) */
extern void fig8_draw(void *work);          /* 8C0C533C (fig8_ctl.c) */

/* 8C0C6BAC: the controller's step in its shape phase: its place sways (speed to 2.5; the waves start at its place, y + 20,
   z 1.0004); state 0 waits 60 frames, then the shape's hit object is live; state 1 fires a fan of wisps from both sides
   of the angle every other frame between frames 60 and 240 (with a piece every fourth) and, at 0x105, makes its two
   fans; state 2 sets the shape up (period 0x51, step 0x1000); state 3 counts a period of frames, the rock (turn z)
   starts 16 frames before its end and swings between 98304 and 0 for 16 frames, and, while the period is under 55, a
   wave of wisps aimed at the ship leaves every third of the period (9 or 10, by the pattern) with a piece */
void fig8_shape_step(Fig8Shape *w)
{
    Uint16 gap[5];
    Uint32 gap_n;
    Uint32 flags;
    Float t;
    Sint32 s, ang;
    Uint8 n, k;
    Sint32 lim[3];
    Sint32 sub[3];

    gap[0] = DAT_8c11448c[0];
    gap[1] = DAT_8c11448c[1];
    gap[2] = DAT_8c11448c[2];
    gap[3] = DAT_8c11448c[3];
    gap[4] = DAT_8c11448c[4];
    if (w->speed < 2.5f) {
        w->speed = w->speed + 0.0125f;
    }
    w->angle = w->angle + 0x80;
    w->x = w->speed * njSin(w->angle);
    w->y = w->speed * njCos(w->angle << 1) + 15.0f;
    w->pos[0] = w->x;
    w->pos[1] = w->y + 20.0f;
    w->pos[2] = 1.0004f;
    gap_n = gap[w->level];
    switch (w->state) {
    case 0:
        if (w->timer++ == 60) {
            w->shape_obj.kind &= 0xFF7D;
            w->flag_04 = 1;
            w->timer = 0;
            w->state++;
        }
        break;
    case 1:
        if (w->timer > 60 && w->timer < 0xF0 && (w->timer & 1) == 0) {
            if ((w->shape_obj.team & 1) == 0) {
                flags = 0x22;
            } else {
                flags = 0x11;
            }
            ang = w->timer * 0x100 - 0x1800;
            wisp_aim_c(0.475f, flags, (NJS_POINT3 *)w->pos, ang);
            wisp_aim_c(0.475f, flags, (NJS_POINT3 *)w->pos, -ang);
            if ((w->timer & 3) == 0) {
                spark_piece_make((Uint8 *)w, 0);
            }
        }
        if (w->timer > 0x104) {
            w->timer = 0;
            fig8_fan_make(w, (Sint32 (*)(void *))spark_aim_step, 0, 1);
            fig8_fan_make(w, (Sint32 (*)(void *))spark_aim_step, 1, 0);
            w->state++;
        } else {
            w->timer++;
        }
        break;
    case 2:
        slot_spread_set((Uint8 *)w);
        w->rock_on = 0;
        w->rock_t = 0;
        w->tick = 0;
        w->period = 0x51;
        w->timer = 0;
        w->wave_n = 0;
        w->step = 0x1000;
        w->state++;
        break;
    case 3:
        w->tick++;
        if (w->period == w->tick) {
            if (gap_n < w->period) {
                w->period -= 2;
            }
            w->tick = 0;
            slot_spread_set((Uint8 *)w);
        } else if (w->tick == w->period - 16) {
            w->rock_on = 1;
            if ((w->shape_obj.team & 1) == 0) {
                w->rock_a = 98304.0f;
                w->rock_b = 0.0f;
            } else {
                w->rock_a = 0.0f;
                w->rock_b = 98304.0f;
            }
        }
        if (w->rock_on != 0) {
            w->rock_t++;
            if (w->rock_t == 8) {
                if ((w->shape_obj.team & 1) == 0) {
                    w->shape_obj.team = 0x35;
                } else {
                    w->shape_obj.team = 0x36;
                }
            }
            t = njCos((Uint32)w->rock_t << 11) * 0.5f + 0.5f;
            w->turn_z = (Sint32)(w->rock_b * (1.0f - t) + w->rock_a * t);
            if (w->rock_t == 16) {
                w->rock_on = 0;
                w->rock_t = 0;
            }
        }
        if ((stage_state_q[0x2C] & 4) != 0) {
            w->step = 0x1000;
            w->period += 0x18;
            if (w->period > 0x51) {
                w->period = 0x51;
            }
        }
        if (w->period < 0x37) {
            if (w->tick % (w->period / 3) == 0) {
                s = w->step;
                ang = aim_angle(2, w->pos);
                if ((w->wave_n & 1) == 0) {
                    ang = ang - ((s >> 1) + s * 4);
                    n = 10;
                } else {
                    lim[0] = DAT_8c114498[0];
                    lim[1] = DAT_8c114498[1];
                    lim[2] = DAT_8c114498[2];
                    sub[0] = DAT_8c1144a4[0];
                    sub[1] = DAT_8c1144a4[1];
                    sub[2] = DAT_8c1144a4[2];
                    ang = ang + s * -4;
                    n = 9;
                    if (w->step > lim[DAT_8c174e18]) {
                        w->step = w->step - sub[DAT_8c174e18];
                    }
                }
                if ((w->shape_obj.team & 1) == 0) {
                    flags = 0x22;
                } else {
                    flags = 0x11;
                }
                for (k = 0; k < n; k++) {
                    wisp_aim_c(0.375f, flags, (NJS_POINT3 *)w->pos, ang);
                    ang += s;
                }
                w->wave_n++;
            }
            if ((w->timer & 3) == 0) {
                spark_piece_make((Uint8 *)w, (w->shape_obj.team & 1) == 0);
            }
            w->timer++;
        }
        break;
    }
}

/* 8C0C7EB4: makes the figure-eight controller: its task (update FUN_8c0c7148, draw fig8_draw, list 3, work 0x4608), its
   shape set up (0x1000), its model 0x30000's nodes with the hooks of shape_points_a (node 1) and the matrices at +0x504
   and +0x544 (nodes 3, 4), its end fig8_end, its flags and motion cleared, its nine hit objects (hit points by the
   stage setting; the arms', the sides' and the shape's live bits set), its place (0, 38, -17.5) and turn (y 0x8000),
   the argument at +2 and its phase 0 */
void fig8_make(Uint8 kind)
{
    Fig8Ctl *w;
    Uint32 hp;

    w = task_create(FUN_8c0c7148, fig8_draw, 0x4608, 3);
    if (w != 0) {
        njInitShape((Uint8 *)w + 0x608, 0x1000);
        w->nodes = model_nodes_open(0x30000);
        w->nodes[1].before = (void (*)(void *))shape_points_a;
        w->nodes[3].before = (void (*)(void *))shape_matrix_504;
        w->nodes[4].before = (void (*)(void *))shape_matrix_544;
        ((Task *)w - 1)->end = fig8_end;
        w->show_07 = 0;
        w->show_09 = 0;
        w->show_0a = 0;
        ((Uint8 *)w)[0x19D] = 0;
        ((Uint8 *)w)[0x19C] = 0;
        w->motion = 0;
        w->frame = 0.0f;
        ((Float *)w)[0x1A4 / 4] = 0.0f;
        ((Uint8 *)w)[0x1A8] = 0;
        ((Uint8 *)w)[0x1AA] = 0;
        ((Uint8 *)w)[0x1A9] = 0;
        ((Uint8 *)w)[0x1AB] = 0;
        ((Float *)w)[0x1AC / 4] = 0.0f;
        ((Float *)w)[0x1B0 / 4] = 0.0f;
        obj_init(&w->obj[4], 0x35, 1, 1, DAT_8c1144c0, DAT_8c1144c0);
        w->obj[4].kind |= 2;
        if (DAT_8c174e18 == 0) {
            hp = 400;
        } else {
            hp = 600;
        }
        obj_make(w, &w->obj[0], 0x36, hp, 1, DAT_8c1144e8, DAT_8c1144f8);
        w->obj[0].kind |= 0x82;
        obj_make(w, &w->obj[1], 0x35, hp, 1, DAT_8c1144e8, DAT_8c1144f8);
        w->obj[1].kind |= 0x82;
        obj_make(w, &w->obj[2], 0x35, hp, 1, DAT_8c1144e8, DAT_8c1144f8);
        w->obj[2].kind |= 0x82;
        obj_make(w, &w->obj[3], 0x36, hp, 1, DAT_8c1144e8, DAT_8c1144f8);
        w->obj[3].kind |= 0x82;
        obj_init(&w->obj[7], 0x35, 1, 1, DAT_8c114518, DAT_8c114518);
        w->obj[7].kind |= 2;
        if (DAT_8c174e18 == 0) {
            hp = 600;
        } else {
            hp = 800;
        }
        obj_make(w, &w->obj[5], 0x36, hp, 1, DAT_8c114550, DAT_8c114568);
        w->obj[5].kind |= 0x82;
        obj_make(w, &w->obj[6], 0x35, hp, 1, DAT_8c1145b0, DAT_8c1145c8);
        w->obj[6].kind |= 0x82;
        if (DAT_8c174e18 == 0) {
            hp = 4000;
        } else {
            hp = 6000;
        }
        obj_make(w, &w->obj[8], 0x35, hp, 1, DAT_8c1145f0, DAT_8c1145f8);
        w->obj[8].kind |= 0x82;
        w->x = 0.0f;
        w->y = 38.0f;
        w->z = -17.5f;
        w->turn_x = 0;
        w->turn_y = 0x8000;
        w->turn_z = 0;
        w->pad_02 = kind;
        w->phase = 0;
    }
}
