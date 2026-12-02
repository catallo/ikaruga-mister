/* rank_timeout.c: the ranking's timeout task (rank_timeout.h): its work is 4 bytes, the state (+0), a count (+1) and a
   timer (+2, a halfword). It counts frames until 3600 (60 seconds) or a button of either pad is pressed, then counts its
   count down by 15 a frame and ends the task when that runs out. */
#include "sdk.h"
#include "task.h"
#include "game.h"
#include "main.h"
#include "rank_timeout.h"

extern void play_data_draw(void *work);      /* 8C0D2CD0: the ranking's draw of this task (play_data_draw.c) */

/* 8C0D3260: state 0 counts the timer and moves to 1 after 0xE10 frames or on a press (bits 0x3070F of either pad);
   state 1 counts the count down by 15 a frame and ends the task when the count is 15 or less */
void rank_timeout_update(void *work)
{
    Uint8 *w = work;
    Uint16 timer;

    if (w[0] == 0) {
        timer = *(Uint16 *)(w + 2);
        timer = timer + 1;
        *(Uint16 *)(w + 2) = timer;
        if (timer > 0xE10 || (pad1_q[0]->pressed & 0x3070F) != 0 || (pad1_q[1]->pressed & 0x3070F) != 0) {
            w[0] = w[0] + 1;
        }
    } else if (w[0] == 1) {
        if (w[1] < 0x10) {
            task_end(w);
        } else {
            w[1] = w[1] - 0xF;
        }
    }
}

/* 8C0D32D4: the task made (rank_timeout_update, the ranking's draw 8C0D2CD0, work 4, list 0): state 0, count 0xFF, timer 0 */
void rank_timeout_make(void)
{
    Uint8 *w;

    w = task_create(rank_timeout_update, play_data_draw, 4, 0);
    if (w != 0) {
        w[0] = 0;
        w[1] = 0xFF;
        *(Uint16 *)(w + 2) = 0;
    }
}
