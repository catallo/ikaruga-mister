/* mark.c: the stage marks (mark.h): a task that makes a mark, waits for the stage to pass its place, swings it, and draws
   three or five models of it along the stage. */
#include "sdk.h"
#include "task.h"
#include "mark.h"
#include "game.h"
#include "model.h"

extern Sint32 g_frame_run;                  /* 8C174E04: frames of tasks run */
extern Uint8 DAT_8c1e7d39;                  /* 8C1E7D39: stage_state_q +0x15, the section (2 has three marks, others five) */
extern Float DAT_8c1e7d64;                  /* 8C1E7D64: stage_state_q +0x40, a float the mark waits for (650) */
extern Float DAT_8c1e7e7c;                  /* 8C1E7E7C: stage_state_q +0x158, the stage's place */

/* 8C0CCFE4: a mark's draw: at its place along the stage (from the stage's place, 400 a step, from 535 up) and its turn,
   the model three times (section 2) or five, each 400 further on; nothing while the place is 534 or less */
void mark_draw(void *work)
{
    Mark *m = work;
    Sint32 place;
    Uint16 n, i;

    place = (Sint32)((DAT_8c1e7e7c - 535.0f) / 400.0f) * 400 + 0x217;
    if (place > 0x216) {
        n = U8(DAT_8c1e7d39) == 2 ? 3 : 5;
        njPushMatrixEx();
        njTranslate(0, 0.0f, (Float)place, -16510.0f);
        njRotateY(0, m->angle);
        for (i = 0; i < n; i++) {
            model_draw(0x40000000, 0xA0001);
            njTranslate(0, 0.0f, 400.0f, 0.0f);
        }
        njPopMatrixEx();
    }
}

/* 8C0CD0D4: a mark's update: its state (0 resets it and goes on to 1; 1 waits for the stage's float to pass 650; 2 swings
   every eighth frame, its count going up to 128 then down to -128 and its direction changing at each end); its angle takes
   the count every frame */
void mark_update(void *work)
{
    Mark *m = work;

    switch (m->state) {
    case 0:
        m->angle = 0;
        m->flag = 0;
        m->counter = 0;
        m->state++;
        /* fall through */
    case 1:
        if (DAT_8c1e7d64 > 650.0f) {
            m->state++;
        }
        break;
    case 2:
        if ((g_frame_run & 7) == 0) {
            if (m->flag == 0) {
                if (m->counter < 128) {
                    m->counter++;
                } else {
                    m->flag ^= 1;
                }
            } else {
                if (m->counter > -128) {
                    m->counter--;
                } else {
                    m->flag ^= 1;
                }
            }
        }
        break;
    default:
        break;
    }
    m->angle += m->counter;
}

/* 8C0CD168: makes a mark: its task (update 8C0CD0D4, draw 8C0CCFE4, work 0xC, list 0), its state 0 */
void mark_make(void)
{
    Uint8 *w = task_create(mark_update, mark_draw, 12, 0);

    if (w != 0) {
        *w = 0;
    }
}
