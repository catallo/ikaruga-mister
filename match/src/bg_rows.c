/* bg_rows.c: the background's rows of models (bg_rows.h): a task with no work, whose draw puts three rows of models
   400 apart from the row nearest the camera's depth (the last row is a model of its own at -16000), and whose update
   ends it when stage byte 0x15 is 1. */
#include "sdk.h"
#include "task.h"
#include "model.h"
#include "bg_rows.h"

extern Uint8 stage_state_q[];               /* 8C1E7D24: the stage's state (byte 0x15: 1 ends the rows) */
extern Float DAT_8c1e7e80;                  /* 8C1E7E80: the camera's depth, which the rows are placed from */

/* 8C0CC9D4: the rows' update: ends the task when stage byte 0x15 is 1 */
void bg_rows_update(void *work)
{
    if (stage_state_q[0x15] == 1) {
        task_end(work);
    }
}

/* 8C0CC8E0: the rows' draw: the row nearest the camera's depth (rounded down to 400) and the two rows beyond it,
   each 400 further away; a row at -16000 is drawn by model 0 instead, and ends the rows */
void bg_rows_draw(void *work)
{
    Sint32 z;
    Sint32 i = 0;

    (void)work;
    z = (Sint32)(DAT_8c1e7e80 / 400.0f) * 400;
    njPushMatrixEx();
    njTranslate(0, 0.0f, 0.0f, (Float)z);
    do {
        if (z >= -16000) {
            if (z == -16000) {
                njTranslate(0, 0.0f, 0.0f, -100.0f);
                model_draw(0x40000000, 0x80000);
                break;
            }
            model_draw(0x40000000, 0x80001);
        }
        njTranslate(0, 0.0f, 0.0f, -400.0f);
        i++;
        z = z - 400;
    } while (i < 3);
    njPopMatrixEx();
}

/* 8C0CC9F8: makes the rows' task: no work, list 0 */
void bg_rows_make(void)
{
    task_create(bg_rows_update, bg_rows_draw, 0, 0);
}
