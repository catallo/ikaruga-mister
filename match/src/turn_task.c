/* turn_task.c: a turning task (turn_task_make, a task of list 0 with no room of its own): its update turns its angle
   by 1 a frame and takes 400 off it past 400 (turn_task_update); its draw puts the part group DAT_8c116e64 (obj_draw_parts,
   2 parts) along z: once at the angle less 400, then twice at 400 (turn_task_draw). turn_task_make_jump is what the
   scene 11 script calls: a jump to turn_task_make. */
#include "sdk.h"
#include "task.h"
#include "object.h"
#include "model.h"

extern ObjPart DAT_8c116e64[];                      /* 8C116E64: the turning group's parts (data, not named here) */

/* 8C0D519C: a turning task's update: its angle (the work's float) goes up by 1, and down by 400 past 400 */
void turn_task_update(void *work)
{
    Float *a = work;

    *a = *a + 1.0f;
    if (*a > 400.0f) {
        *a = *a - 400.0f;
    }
}

/* 8C0D5124: a turning task's draw: the group at z = its angle less 400, then twice at z 400 */
void turn_task_draw(void *work)
{
    Float *a = work;

    njPushMatrixEx();
    njTranslate(0, 0.0f, 0.0f, *a - 400.0f);
    obj_draw_parts(DAT_8c116e64, 2);
    njTranslate(0, 0.0f, 0.0f, 400.0f);
    obj_draw_parts(DAT_8c116e64, 2);
    njTranslate(0, 0.0f, 0.0f, 400.0f);
    obj_draw_parts(DAT_8c116e64, 2);
    njPopMatrixEx();
}

/* 8C0D51BC: makes a turning task (update turn_task_update, draw turn_task_draw, no room, list 0) and sets its angle to 0 */
void turn_task_make(void)
{
    Float *w;

    w = task_create(turn_task_update, turn_task_draw, 0, 0);
    if (w != 0) {
        *w = 0.0f;
    }
}

/* 8C0D51E4: the entry the scene 11 script calls: a jump to turn_task_make */
void turn_task_make_jump(void)
{
    turn_task_make();
}
