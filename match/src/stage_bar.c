/* stage_bar.c: the stage's progress bar: a task on list 5 (stage_hud_create_q) of three quads, vertical bars of the
   stage's places (the done part, the current section, the rest), drawn by FUN_8c08fc9c. stage_bar_set takes a
   section's start and end from a stage event; hud_point_turn and hud_point_place turn and place a HUD point, its
   depth pushed back by the camera's distance. */
#include "sdk.h"
#include "task.h"
#include "camera.h"
#include "ikmath.h"
#include "stage_bar.h"

extern Uint32 DAT_8c0e07c0[];                       /* 8C0E07C0: colours of the section's bar (a table) */
extern Uint32 DAT_8c0e07c4[];                       /* 8C0E07C4: colours of the done part (a table) */
extern Uint8 DAT_8c0e0420;                          /* 8C0E0420: the stage's current section */
extern StageBar *DAT_8c1ffde0;                      /* 8C1FFDE0: the stage bar's work (stage_hud_create_q) */
extern void FUN_8c08fc3c(BarQuad *q, Uint32 colour, Uint32 start, Uint32 end);  /* a quad's vertices */
extern void FUN_8c08fc9c(void *work);               /* 8C08FC9C: the bar's draw */

/* 8C08FD34: the stage bar's update: state 0 sets its quads from start and end (the places of the section), state
   1 waits 91 frames, then the last quad is set to the stage's end (400) */
void stage_bar_update(void *work)
{
    StageBar *b = work;
    Uint32 k;
    Uint32 rem;

    if (b->state == 0) {
        if (b->start == 0) {
            if (b->end < 400) {
                FUN_8c08fc3c(&b->q[1], DAT_8c0e07c0[0], 0, b->end);
                FUN_8c08fc3c(&b->q[2], 0x40000000, b->end, 400);
            } else {
                FUN_8c08fc3c(&b->q[1], DAT_8c0e07c0[0], 0, 400);
            }
        } else if (b->end < 400) {
            FUN_8c08fc3c(&b->q[0], DAT_8c0e07c4[0], 0, b->start);
            FUN_8c08fc3c(&b->q[1], DAT_8c0e07c0[0], b->start, b->end);
            FUN_8c08fc3c(&b->q[2], 0x40000000, b->end, 400);
        } else {
            k = 0;
            rem = b->start;
            while (400 < rem) {
                rem = rem - 400;
                k++;
            }
            FUN_8c08fc3c(&b->q[0], DAT_8c0e07c4[k], 0, rem);
            FUN_8c08fc3c(&b->q[1], DAT_8c0e07c0[k], rem, 400);
        }
        b->timer = 0;
        b->state = 1;
    } else if (b->state == 1 && b->timer++ > 0x5a) {
        FUN_8c08fc3c(&b->q[2], 0x40000000, 0, 400);
        b->state = 2;
    }
}

/* 8C08FEC8: makes the stage bar (task stage_bar_update, FUN_8c08fc9c, work 0xC8, list 5): its level 200, its
   state 2 (its last quad only), every vertex's z 1.00, and keeps it as the stage's bar */
void stage_hud_create_q(void)
{
    StageBar *b;
    Sint32 i;
    BarVertex *v;

    b = task_create(stage_bar_update, FUN_8c08fc9c, 200, 5);
    if (b != 0) {
        ((Task *)((Uint8 *)b - sizeof(Task)))->level = 200;
        b->start = 0;
        b->state = 2;
        v = (BarVertex *)b->q;
        for (i = 0; i < 12; i++) {
            *(Uint32 *)&v[i].z = 0x3F8037B5;            /* 1.0017 as the game has it */
        }
        FUN_8c08fc3c(&b->q[2], 0x40000000, 0, 400);
    }
    DAT_8c1ffde0 = b;
}

/* 8C08FF98: a stage event for a section: when it is the stage's current section, the bar takes its start and end
   and starts again at state 0 */
void stage_bar_set(void *ev)
{
    Uint8 *e = ev;

    if (e[0xC] != 0xFF && DAT_8c0e0420 == e[0xC]) {
        DAT_8c1ffde0->start = *(Uint16 *)(e + 8);
        DAT_8c1ffde0->end = *(Uint16 *)(e + 10);
        DAT_8c1ffde0->state = 0;
    }
}

/* 8C08FFE8: a HUD point turned a quarter (calc_point_rot), its depth pushed back by the camera's distance */
void hud_point_turn(NJS_POINT3 *ps, NJS_POINT3 *pd)
{
    calc_point_rot(ps, pd);
    pd->z = pd->z + (Float)DAT_8c1e7e90->dist;
}

/* 8C090014: a HUD point placed through the matrix (translation_rot), its depth pushed back by the camera's distance */
void hud_point_place(NJS_POINT3 *p)
{
    translation_rot(p);
    p->z = p->z + (Float)DAT_8c1e7e90->dist;
}
