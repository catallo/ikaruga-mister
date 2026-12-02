/* hold_strip_update.c: the update of the strip task (hold_strip_update.h): it turns toward the last boss's core and flies at it,
   remembering its places; once within 10 of the core it sheds a piece and the trail drawn from its places fades away. */
#include "sdk.h"
#include "task.h"
#include "script.h"
#include "piece_fx.h"
#include "hold_strip_update.h"

extern Float *DAT_8c200e18;                         /* 8C200E18: the core's place (fig8_core_update) */
extern Float rand_f(void);                          /* 8C07954C */
extern Sint32 angle_diff(Sint32 a, Sint32 b);       /* 8C088B00 */

/* 8C0CE8F0: the strip's update. State 0: while 10 or more from the core (x and y), it aims at it (again every frame once
   its wait of 16 frames is over), turns toward it (its rate up by 0x100 to 0x400, or half the difference once that is
   enough), speeds up (by 1.25 to 5 when the difference is up to 0x2800, else by 0.75 to 0.25), moves and notes its place;
   nearer than 10: state 1, the head of the history steps back, a piece is made and the points count down; state 2: the
   alpha down 16 a frame. Each frame the ribbon's corners are made from the history (the first point at its heading
   turned half a turn, the others across the line to the point before), in the view of the stage's path, and its place in
   the view too */
void hold_strip_update(HoldStripWork *w)
{
    Float dx, dy, fx, fy, sn, cs, v;
    Float at[3];
    Float in[3];
    Float vec[3];
    Sint32 d, ad, a, n;
    Uint32 head, i, flags;

    if (w->state == 0) {
        dx = w->x - DAT_8c200e18[0];
        dy = w->y - DAT_8c200e18[1];
        if (100.0f <= dx * dx + dy * dy) {
            if (w->wait == 0) {
                w->aim = (Sint32)(atan2f(-(DAT_8c200e18[0] - w->x), DAT_8c200e18[1] - w->y) * 10430.381f);
            } else {
                w->wait--;
            }
            d = angle_diff(w->aim, w->angle);
            ad = d > 0 ? d : -d;
            if (w->dir == 0) {
                w->dir = d > 0 ? 1 : 2;
                w->rate = 0x100;
            }
            if (w->rate < ad) {
                w->rate += 0x100;
                if (w->rate > 0x400) {
                    w->rate = 0x400;
                }
                if (w->dir == 1) {
                    w->angle += w->rate;
                } else {
                    w->angle -= w->rate;
                }
            } else {
                w->dir = d > 0 ? 1 : 2;
                if (w->dir == 1) {
                    w->angle += ad >> 1;
                } else {
                    w->angle -= ad >> 1;
                }
            }
            if (ad > 0x2800) {
                w->speed = w->speed * 0.75f;
                if (w->speed < 0.25f) {
                    w->speed = 0.25f;
                }
            } else {
                w->speed = w->speed * 1.25f;
                if (w->speed > 5.0f) {
                    w->speed = 5.0f;
                }
            }
            vec[0] = 0.0f;
            vec[1] = w->speed;
            vec[2] = 0.0f;
            njPushMatrixEx();
            njRotateZ(0, w->angle);
            njCalcPointEx((NJS_POINT3 *)vec, (NJS_POINT3 *)w->vel);
            njPopMatrixEx();
            w->x = w->x + w->vel[0];
            w->y = w->y + w->vel[1];
            w->hist[w->head][0] = w->x;
            w->hist[w->head][1] = w->y;
            goto trail;
        }
        w->state = 1;
    }
    if (w->state == 1) {
        w->head--;
        w->head &= 0xF;
        flags = (w->flags & 1) == 0 ? 4 : 0;
        piece_spawn(0x40 | flags, w, (NJS_POINT3 *)w->view, rand_f() * 0.25f + 0.75f, 0.0f);
        w->count--;
        if (w->count < 2) {
            task_end(w);
            return;
        }
        w->state = 2;
    } else {
        if (w->alpha < 0x10 || (w->count--, w->count < 2)) {
            task_end(w);
            return;
        }
        w->alpha -= 0x10;
    }
trail:
    if (w->state == 0 && w->count < 16) {
        w->count++;
    }
    if (w->count >= 2) {
        if (w->state == 0) {
            w->v0 = 0.0f;
            if (w->count < 16) {
                w->dv = 1.0f / (Float)(w->count - 1);
                n = w->count << 1;
            } else {
                n = 0x20;
                w->dv = 0.06666667f;
            }
        } else {
            w->v0 = (Float)(16 - w->count) * 0.06666667f;
            w->dv = (1.0f - w->v0) / (Float)(w->count - 1);
            n = w->count << 1;
        }
        head = w->head;
        njPushMatrixEx();
        njTranslateEx(&stage_state_q.path_pos);
        njRotateY(0, stage_state_q.path_ang[1]);
        njRotateX(0, stage_state_q.path_ang[0]);
        njRotateZ(0, -stage_state_q.path_extra);
        njRotateY(0, stage_state_q.path_ang[2]);
        v = w->v0;
        fx = 0.0f;
        fy = 0.0f;
        for (i = 0; (Uint16)i < (Uint16)n; i += 2) {
            if ((Uint16)i == 0) {
                a = w->angle + 0x8000;
            } else {
                a = (Sint32)(atan2f(-(w->hist[head][0] - fx), w->hist[head][1] - fy) * 10430.381f);
            }
            sn = njSin(a);
            cs = njCos(a);
            cs = cs * 1.0f;
            sn = sn * 1.0f;
            at[0] = w->hist[head][0] - cs;
            at[1] = DAT_8c1e7e90->unk_94 - (Float)DAT_8c1e7e90->dist;
            at[2] = -(w->hist[head][1] - sn);
            njCalcPointEx((NJS_POINT3 *)at, (NJS_POINT3 *)&w->verts[i]);
            w->verts[i].col = (Uint32)w->alpha << 24 | 0xFFFFFF;
            w->verts[i].u = 0.0f;
            w->verts[i].v = v;
            at[0] = w->hist[head][0] + cs;
            at[1] = DAT_8c1e7e90->unk_94 - (Float)DAT_8c1e7e90->dist;
            at[2] = -(w->hist[head][1] + sn);
            njCalcPointEx((NJS_POINT3 *)at, (NJS_POINT3 *)&w->verts[i + 1]);
            w->verts[i + 1].col = (Uint32)w->alpha << 24 | 0xFFFFFF;
            w->verts[i + 1].u = 0.5f;
            w->verts[i + 1].v = v;
            v = w->dv + v;
            fx = w->hist[head][0];
            fy = w->hist[head][1];
            head = (head - 1) & 0xF;
        }
        njPopMatrixEx();
    }
    if (w->state == 0) {
        w->head++;
        w->head &= 0xF;
    }
    njPushMatrixEx();
    njTranslateEx(&stage_state_q.path_pos);
    njRotateY(0, stage_state_q.path_ang[1]);
    njRotateX(0, stage_state_q.path_ang[0]);
    njRotateZ(0, -stage_state_q.path_extra);
    njRotateY(0, stage_state_q.path_ang[2]);
    in[0] = w->x;
    in[1] = 0.0f;
    in[2] = -w->y;
    njCalcPointEx((NJS_POINT3 *)in, (NJS_POINT3 *)w->view);
    njPopMatrixEx();
}
