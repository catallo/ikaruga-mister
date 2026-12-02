/* stage_end.c: the stage's end marker: a task on list 0 (work: one word) drawn as model 4:0 with the word as its
   flags (stage_end_set gives it), which ends once the stage's position is past 2700 */
#include "sdk.h"
#include "task.h"
#include "model.h"
#include "stage_end.h"

extern Float stage_pos;                               /* 8C1E7D64: the stage's position */

/* 8C09D488: the marker's update: it ends once the stage's position is past 2700 */
void stage_end_update(void *work)
{
    if (stage_pos > 2700.0f) {
        task_end(work);
    }
}

/* 8C09D4B0: the marker's draw: model 4:0 with its word and 0x40000000 as flags */
void stage_end_draw(void *work)
{
    njPushMatrixEx();
    model_draw(*(Uint32 *)work | 0x40000000, 0x40000);
    njPopMatrixEx();
}

/* 8C09D4E8: sets the word of the marker (stage_end_word) */
void stage_end_set(Uint32 flags)
{
    *stage_end_word = flags;
}

/* 8C09D4F4: makes the marker (task on list 0, work 4 bytes, its word 0), kept in stage_end_word */
void stage_end_create(void)
{
    stage_end_word = task_create(stage_end_update, stage_end_draw, 4, 0);
    if (stage_end_word != 0) {
        *stage_end_word = 0;
    }
}
