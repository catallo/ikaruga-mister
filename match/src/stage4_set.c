/* stage4_set.c: stage 4's set: the three event tables its script hands to stage_events_create, the area task that
   probes a part's three boxes at its place (stage4_area_make makes it; it ends when the part's flag is clear), the
   part's turn matrix, its draw (its model, and two more at its matrices when their flags are set) and its start
   values (stage4_part_init, called by the part's update). */
#include "sdk.h"
#include "task.h"
#include "area.h"
#include "collide.h"
#include "model.h"
#include "stage_events.h"
#include "stage4_set.h"

extern EventRec DAT_8c0f425c[];         /* 8C0F425C: the first table of stage 4's timed events */
extern EventRec DAT_8c0f4b44[];         /* 8C0F4B44: the second */
extern EventRec DAT_8c0f613c[];         /* 8C0F613C: the third */
extern Float DAT_8c0f6940[];            /* 8C0F6940: the first area's four points */
extern Float DAT_8c0f6960[];            /* 8C0F6960: the second's */
extern Float DAT_8c0f6980[];            /* 8C0F6980: the third's */
extern void FUN_8c0bc660(Stage4Part *p, Sint32 side, Sint32 index);   /* 8C0BC660: stage4_gun_make */
extern void FUN_8c0bca74(Stage4Part *p, Sint32 a, Sint32 b); /* 8C0BCA74: a part's step (not named yet) */

/* 8C0B8148: stage 4's first table of events (stage_events_create) */
void stage4_events_a(void)
{
    stage_events_create(DAT_8c0f425c);
}

/* 8C0B8158: stage 4's second table of events */
void stage4_events_b(void)
{
    stage_events_create(DAT_8c0f4b44);
}

/* 8C0B8168: stage 4's third table of events */
void stage4_events_c(void)
{
    stage_events_create(DAT_8c0f613c);
}

/* 8C0B8178: the area task's update: it ends when the part's flag at +0x2D is clear; else it probes its first box at
   its place, and, when the part's flag at +0x2E is set, its other two boxes too */
void stage4_area_update(void *work)
{
    Stage4Area *w = work;

    if (w->part->area_on == 0) {
        task_end(w);
    } else {
        area_add(w->pos, &w->a0);
        if (w->part->area_hit != 0) {
            area_add(w->pos, &w->a1);
            area_add(w->pos, &w->a2);
        }
    }
}

/* 8C0B81D0: makes the area task for part p (list 1, work 0x58): its place is 0, its three boxes are set from
   the stage's four-point tables */
void stage4_area_make(Stage4Part *p)
{
    Stage4Area *w = task_create(stage4_area_update, 0, 0x58, 1);

    if (w != 0) {
        w->part = p;
        w->pos[2] = 0.0f;
        w->pos[1] = 0.0f;
        w->pos[0] = 0.0f;
        box_init((HitBox *)&w->a0, DAT_8c0f6940, 4);
        box_init((HitBox *)&w->a1, DAT_8c0f6960, 4);
        box_init((HitBox *)&w->a2, DAT_8c0f6980, 4);
    }
}

/* 8C0B826C: the part's turn about Y (less its angle at +0x10), its matrix kept at +0xB4 */
void stage4_part_turn_matrix(Stage4Part *p)
{
    njRotateY(0, -p->turn);
    njGetMatrix(&p->mat_b4);
}

/* 8C0B8380: the part's draw: its model (0x20001, at its frame and its node tree, with its motion), its own two
   models (0x20008 at the matrix +0x2F4 when +0x3D is set, 0x20009 at +0x334 when +0x3E is set) */
void stage4_part_draw(Stage4Part *p)
{
    njPushMatrixEx();
    njTranslateEx(&p->pos);
    njGetMatrix(&p->mat_74);
    njRotateY(0, p->turn);
    model_draw_nodes_motion(p->frame, 0x40000000, 0x20001, p->nodes, p, p->motion);
    njPopMatrixEx();
    if (p->draw_a != 0) {
        njPushMatrixEx();
        njSetMatrix(0, &p->mat_2f4);
        model_draw(0x40000000, 0x20008);
        njPopMatrixEx();
    }
    if (p->draw_b != 0) {
        njPushMatrixEx();
        njSetMatrix(0, &p->mat_334);
        model_draw(0x40000000, 0x20009);
        njPopMatrixEx();
    }
}

/* 8C0B8474: the part's start values: flags +0x2F to +0x31 clear, +0x3C 2, two steps of 8C0BC660 (0 and 1), +0x3F 4,
   and four steps of 8C0BCA74 (0,0; 1,1; 1,2; 0,3) */
void stage4_part_init(Stage4Part *p)
{
    p->unk_2f[0] = 0;
    p->unk_2f[1] = 0;
    p->unk_2f[2] = 0;
    p->unk_3c = 2;
    FUN_8c0bc660(p, 0, 0);
    FUN_8c0bc660(p, 1, 1);
    p->unk_3f = 4;
    FUN_8c0bca74(p, 0, 0);
    FUN_8c0bca74(p, 1, 1);
    FUN_8c0bca74(p, 1, 2);
    FUN_8c0bca74(p, 0, 3);
}
