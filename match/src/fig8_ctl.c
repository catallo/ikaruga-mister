/* fig8_ctl.c: the figure-eight controller (task 8C0C7EB4, work 0x4608): its draw, and the bolt-ring phase of its step. */
#include "sdk.h"
#include "model.h"
#include "obj_draw.h"
#include "collide.h"
#include "camera.h"
#include "light.h"
#include "ikmath.h"
#include "sound.h"
#include "seeker.h"
#include "piece_fx.h"
#include "wisp.h"
#include "fig8_fan.h"
#include "fig8_ctl.h"

extern NJS_POINT3 DAT_8c114418[2];          /* 8C114418: the two sides' points */
extern Float DAT_8c1143e8[4][3];            /* 8C1143E8: the four arms' places */
extern Float DAT_8c114430[3];               /* 8C114430: the point light's colour */
extern NJS_POINT3 DAT_8c11443c;             /* 8C11443C: an arm's origin (point_to_field of it is its place) */
extern Uint8 DAT_8c114448[5];               /* 8C114448: the fire gaps, by level */
extern Uint8 stage_state_q[];               /* 8C1E7D24: the stage's state (byte 0x2C bit 2: the pick wait runs up) */
extern Uint32 rand16(void);                 /* 8C079530 */
extern Float rand_f(void);                  /* 8C07954C */
extern void shape_points_b(Uint8 *shape);   /* 8C0C51F0 (shape_pts.c) */
extern void shape_draw(Uint8 *shape);       /* 8C0C52AC (shape_pts.c) */
extern Sint32 bolt_ring_update(void *work); /* 8C0C5B60: a bolt ring's step */

/* 8C0C533C: the controller's draw: at its place (z less the camera's distance) its matrix saved; when its sides show, their
   hit objects listed, their places set, and a light at their middle (or the one left) which makes the model's flags
   lit; the model 0x30000 (turned about x, y, x, z) with its motion; then at the matrix +0x4C4 each arm: its hit object
   and model 0x30003 (place set) or, once gone, model 0x30004; the side models 0x30005; and its shape (matrix +0x584:
   its points, the 0x30006 model and hit object; matrix +0x5C4: the shape's draw) */
void fig8_draw(void *work)
{
    Fig8Ctl *w = work;
    Uint32 flags;
    Sint32 i;
    NJS_POINT3 p, q;
    Uint8 a, b;
    NJS_POINT3 origin;

    njPushMatrixEx();
    njTranslate(0, w->x, w->y, w->z - (Float)DAT_8c1e7e90->dist);
    njGetMatrix(&w->matrix_244);
    flags = 0x40000001;
    if (w->show_09 != 0) {
        hit_list_add(3, &w->obj[7]);
        for (i = 0; i < 2; i++) {
            hit_list_add(3, &w->obj[5 + i]);
            point_to_field(&DAT_8c114418[i], (NJS_POINT2 *)w->side_pt[i]);
            w->side_pt[i][2] = 0.0f;
        }
        if ((w->obj[5].kind & 2) == 0) {
            if (w->side_done[0] == 0) {
                a = w->obj[5].flag & 0xF;
            } else {
                a = 0;
            }
            if (w->side_done[1] == 0) {
                b = w->obj[6].flag & 0xF;
            } else {
                b = 0;
            }
            if (a != 0 || b != 0) {
                if (a != 0 && b != 0) {
                    p.x = (w->obj[5].b2.c[0] + w->obj[6].b2.c[0]) * 0.5f;
                    p.y = (w->obj[5].b2.c[1] + w->obj[6].b2.c[1]) * 0.5f;
                    p.z = (w->obj[5].b2.c[2] + w->obj[6].b2.c[2]) * 0.5f;
                } else if (a != 0) {
                    p.x = w->obj[5].b2.c[0];
                    p.y = w->obj[5].b2.c[1];
                    p.z = w->obj[5].b2.c[2];
                } else {
                    p.x = w->obj[6].b2.c[0];
                    p.y = w->obj[6].b2.c[1];
                    p.z = w->obj[6].b2.c[2];
                }
                calc_point_rot(&p, &q);
                q.y = q.y - 5.0f;
                q.z = q.z + 5.0f;
                light_point(1, &q, DAT_8c114430, 10.0f, 20.0f);
                flags = 0x40004001;
            }
        }
    }
    if (w->show_06 != 0) {
        hit_list_add(3, &w->obj[4]);
    }
    njRotateX(0, 0x4000);
    njRotateY(0, w->turn_y);
    njRotateX(0, w->turn_x);
    njRotateZ(0, w->turn_z);
    model_draw_nodes_motion(w->frame, flags, 0x30000, w->nodes, w, w->motion);
    if (w->show_06 != 0) {
        njPushMatrixEx();
        njSetMatrix(0, &w->matrix_4c4);
        for (i = 0; i < 4; i++) {
            njPushMatrixEx();
            origin = DAT_8c11443c;
            njTranslateEx((NJS_VECTOR *)DAT_8c1143e8[i]);
            if (w->show_07 != 0) {
                hit_list_add(3, &w->obj[i]);
            }
            if (w->done[i] == 0) {
                obj_model_draw(0x40000001, 0x30003, (DrawObj *)&w->obj[i]);
                point_to_field(&origin, (NJS_POINT2 *)w->arm[i]);
                w->arm[i][2] = 0.0f;
            } else {
                Uint32 f = 0x40000001;

                if ((w->obj[i].team & 2) != 0) {
                    f |= 0x10000;
                }
                model_draw(f, 0x30004);
            }
            njPopMatrixEx();
        }
        njPopMatrixEx();
    }
    if (w->show_08 != 0) {
        if (w->side_done[0] != 0) {
            njPushMatrixEx();
            njSetMatrix(0, &w->matrix_504);
            model_draw(0x40000001, 0x30005);
            njPopMatrixEx();
        }
        if (w->side_done[1] != 0) {
            njPushMatrixEx();
            njSetMatrix(0, &w->matrix_544);
            model_draw(0x40000001, 0x30005);
            njPopMatrixEx();
        }
    }
    njPopMatrixEx();
    if (w->show_0a != 0) {
        njPushMatrixEx();
        njSetMatrix(0, &w->matrix_584);
        shape_points_b((Uint8 *)w);
        njRotateY(0, w->shape_y);
        njRotateX(0, w->shape_x);
        njRotateZ(0, w->shape_z);
        obj_model_draw(0x40000001, 0x30006, (DrawObj *)&w->obj[8]);
        hit_list_add(3, &w->obj[8]);
        njPopMatrixEx();
        njPushMatrixEx();
        njSetMatrix(0, &w->matrix_5c4);
        shape_draw((Uint8 *)w);
        njPopMatrixEx();
    }
}

/* 8C0C5E2C: the controller's step in its bolt-ring phase: its place sways (the sine of its angle, 0x80 a frame, and the
   cosine of twice it, at a speed that rises to 2.5); state 0 clears the wisp counters; state 1 at frame 60 makes its two
   fans (bolt rings), frees the arms' hit objects and goes on; state 2 waits 300 frames; state 3 (and 2) lets a seeker
   fly from the next arm still there every 0xC0 frames (the pick wait), and three wisp sets fire from the pieces of
   the arms still there at gaps taken from its level's table, each with a piece spawned beside it */
void fig8_ring_step(Fig8Ctl *w)
{
    Uint8 gap[5];
    Uint8 k;
    Uint8 idx;
    Uint32 flags, r1, r2;
    Sint32 i;

    gap[0] = DAT_8c114448[0];
    gap[1] = DAT_8c114448[1];
    gap[2] = DAT_8c114448[2];
    gap[3] = DAT_8c114448[3];
    gap[4] = DAT_8c114448[4];
    if (w->speed < 2.5f) {
        w->speed = w->speed + 0.0125f;
    }
    w->angle = w->angle + 0x80;
    w->x = w->speed * njSin(w->angle);
    w->y = w->speed * njCos(w->angle << 1) - -38.0f;
    switch (w->state) {
    case 0:
        w->side_a = 0;
        w->count_a = 0;
        w->side_b = 0;
        w->count_b = 0;
        w->side_c = 0;
        w->count_c = 0;
        w->state++;
    case 1:
        if (w->timer == 60) {
            fig8_fan_make(w, bolt_ring_update, 0, 2);
            fig8_fan_make(w, bolt_ring_update, 1, 2);
            w->flag_04 = 1;
            w->obj[0].kind &= 0xFF7D;
            w->obj[1].kind &= 0xFF7D;
            w->obj[2].kind &= 0xFF7D;
            w->obj[3].kind &= 0xFF7D;
            w->pick_wait = 0xC0;
            w->timer = 0;
            w->state++;
        }
        break;
    case 2:
        if (w->timer > 300) {
            w->timer = 0;
            w->state++;
        }
    case 3:
        if ((stage_state_q[0x2C] & 4) != 0) {
            w->pick_wait += 0x180;
        }
        if (w->timer > 300) {
            if (w->pick_wait == 0) {
                for (i = 0; i < 4; i++) {
                    if (w->done[w->pick] == 0) {
                        Uint8 alt;

                        snd_shot_play((NJS_POINT3 *)w->arm[w->pick], 0x101);
                        alt = 1;
                        if (w->pick != 0 && w->pick != 3) {
                            alt = 0;
                        }
                        seeker_create(0.5f, 0.75f, 0.625f, alt, (NJS_POINT3 *)w->arm[w->pick], 0x400, 0x8000);
                        alt = 1;
                        if (w->pick != 0 && w->pick != 3) {
                            alt = 0;
                        }
                        piece_spawn(alt ? 4 : 7, w, (NJS_POINT3 *)w->arm[w->pick], 1.0f, 20.0f);
                        w->pick++;
                        w->pick &= 3;
                        break;
                    }
                    w->pick++;
                    w->pick &= 3;
                }
                w->pick_wait = 0xC0;
            } else {
                w->pick_wait--;
            }
        }
        w->count_a++;
        if (w->count_a >= gap[w->level]) {
            k = w->side_a;
            if (w->done[k] != 0) {
                if ((w->obj[k].team & 1) == 0) {
                    flags = 0x22;
                } else {
                    flags = 0x11;
                }
                r1 = rand16();
                r2 = rand16();
                idx = k * 4 + (r1 & 3);
                wisp_aim_a(rand_f() * 0.05f + 0.3f, flags, (NJS_POINT3 *)w->piece[idx], (r2 & 0x3FFF) + 0x6000);
                piece_spawn((flags & 1) ? 7 : 4, w, (NJS_POINT3 *)w->piece[idx], 0.25f, 20.0f);
            }
            w->count_a = 0;
            w->side_a++;
            w->side_a &= 3;
        }
        w->count_b++;
        if (w->count_b >= (Sint32)(gap[w->level] >> 1)) {
            k = w->side_b;
            if (w->done[k] != 0) {
                if ((w->obj[k].team & 1) == 0) {
                    flags = 0x22;
                } else {
                    flags = 0x11;
                }
                r1 = rand16();
                r2 = rand16();
                idx = k * 4 + (r1 & 3);
                wisp_aim_a(rand_f() * 0.05f + 0.4f, flags, (NJS_POINT3 *)w->piece[idx], (r2 & 0x1FFF) + 0x7000);
                piece_spawn((flags & 1) ? 7 : 4, w, (NJS_POINT3 *)w->piece[idx], 0.25f, 20.0f);
            }
            w->count_b = 0;
            w->side_b++;
            w->side_b &= 3;
        }
        w->count_c++;
        if (w->count_c >= gap[w->level]) {
            k = w->side_c;
            if ((w->obj[k].team & 1) == 0) {
                flags = 0x22;
            } else {
                flags = 0x11;
            }
            r1 = rand16();
            r2 = rand16();
            idx = k * 4 + (r1 & 3);
            wisp_aim_a(0.35f, flags, (NJS_POINT3 *)w->piece[idx], (r2 & 0x1FFF) + 0x7000);
            piece_spawn((flags & 1) ? 7 : 4, w, (NJS_POINT3 *)w->piece[idx], 0.25f, 20.0f);
            w->count_c = 0;
            w->side_c++;
            w->side_c &= 3;
        }
        break;
    }
    w->timer++;
}
