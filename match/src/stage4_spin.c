/* stage4_spin.c: a stage 4 spinning part (stage4_spin.h): a task that turns about Y by its angle (less 8 each frame, plus
   the step at 8C200E14), with its matrix kept in its work; the twelve parts of the spin's model are drawn in its matrix
   by a task of its own, which ends when the spin does. The spin is made by stage4_spin_make (its entry thunk is
   stage4_spin_make_jmp, 8C0C1FD4). */
#include "sdk.h"
#include "task.h"
#include "object.h"
#include "stage4_spin.h"

extern Sint32 DAT_8c200e14;             /* 8C200E14: the spin's step, added to its angle when it is drawn */
extern ObjPart DAT_8c0f6d70[];          /* 8C0F6D70: the twelve parts of the spin's model */

/* 8C0C1EB4: a spin part's draw: its matrix is the spin's (the owner's, at the part's work), then its twelve parts */
void stage4_spin_parts_draw(void *work)
{
    njPushMatrixEx();
    njSetMatrix(0, *(NJS_MATRIX **)work);
    obj_draw_parts(DAT_8c0f6d70, 12);
    njPopMatrixEx();
}

/* 8C0C1EF0: a spin part's update: its end when its owner (the spin) is dying */
void stage4_spin_parts_update(void *work)
{
    void *owner = *(void **)work;

    if (((Task *)owner - 1)->dying != 0) {
        task_end(work);
    }
}

/* 8C0C1F10: makes a spin part (task stage4_spin_parts_update, stage4_spin_parts_draw, list 5, work 4, level 0x81) whose
   work is the spin */
void stage4_spin_parts_make(void *spin)
{
    void **w = task_create(stage4_spin_parts_update, stage4_spin_parts_draw, 4, 5);

    if (w != 0) {
        ((Task *)w - 1)->level = 0x81;
        *w = spin;
    }
}

/* 8C0C1F48: the spin's draw: its matrix in the spin's place turned about Y by its angle plus the step, kept in the work */
void stage4_spin_draw(void *work)
{
    SpinWork *s = work;

    njPushMatrixEx();
    njRotateY(0, s->angle + DAT_8c200e14);
    njGetMatrix(&s->matrix);
    njPopMatrixEx();
}

/* 8C0C1F8C: the spin's update: its angle down by 8 a frame */
void stage4_spin_update(void *work)
{
    SpinWork *s = work;

    s->angle = s->angle - 8;
}

/* 8C0C1F9C: makes a spin (task stage4_spin_update, stage4_spin_draw, list 0, work 0x44): its angle 0, and its parts */
void stage4_spin_make(void)
{
    SpinWork *s = task_create(stage4_spin_update, stage4_spin_draw, 0x44, 0);

    if (s != 0) {
        s->angle = 0;
        stage4_spin_parts_make(s);
    }
}

/* 8C0C1FD4: an alias of stage4_spin_make (a jump to it) */
void stage4_spin_make_jmp(void)
{
    stage4_spin_make();
}
