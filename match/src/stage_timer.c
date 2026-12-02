/* stage_timer.c: a stage's timer (stage_timer.h): its count of frames, and the end that takes one from the stage's count. */
#include "sdk.h"
#include "task.h"
#include "stage_timer.h"

extern void players_dec_26(void);          /* 8C08260C: stage_state_q +0x26 one less */

/* 8C0CD190: a timer's update: its frames (a halfword at its work) go down by one; at 0 it ends and takes one from the
   stage's count (players_dec_26) */
void timer_update(void *work)
{
    Uint16 n = *(Uint16 *)work - 1;

    *(Uint16 *)work = n;
    if (n == 0) {
        task_end(work);
        players_dec_26();
    }
}

/* 8C0CD1B8: makes a timer: its task (update 8C0CD190, no draw, work 2, list 0), with frames to count from */
void timer_make(Uint32 frames)
{
    Uint16 *w = task_create(timer_update, 0, 2, 0);

    if (w != 0) {
        *w = frames;
    }
}
