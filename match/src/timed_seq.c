/* timed_seq.c: a timed sequence: its task walks a list of records (TimedRec, 0x4C bytes each). The record's timer (one of
   two, by its flag) counts the frames; each time it reaches the record's period the record's routine is called, and the
   record moves on after its hold (its events) and ends the sequence when its last flag is set. */
#include "sdk.h"
#include "task.h"
#include "timed_seq.h"

extern Float DAT_8c200df4;              /* 8C200DF4: the frame's time: both timers go down by it at the end of a frame */

/* 8C0AE3DC: the sequence's step. The first frame sets its timers and hold to 0; then, while its record's timer has a
   period in it, the timer goes down by the period, the routine is called (with the record's arg, its float moved by the
   timer), the other timer takes the first's value and goes on by the period (for flag bit 0), and the record moves on
   after its hold. A record with bit 7 ends the sequence. At the end both timers go down by DAT_8c200df4 */
void timed_seq_step(void *work)
{
    TimedSeq *s = work;

    if (s->state == 0) {
        s->timer_a = 0.0f;
        s->timer_b = 0.0f;
        s->hold = 0;
        s->state = s->state + 1;
    } else if (s->state != 1) {
        return;
    }
    for (;;) {
        TimedRec *r = s->rec;
        Float *tm;
        Float period;
        Sint32 next = 0;
        Float *v;

        if ((r->flags & 1) == 0) {
            tm = &s->timer_b;
        } else {
            tm = &s->timer_a;
        }
        period = r->period;
        if (*tm < period) {
            break;
        }
        *tm = *tm - period;
        v = (Float *)(r->arg + 4);
        *v = *v - *tm;
        r->fn(r->arg);
        *v = *v + *tm;
        if ((r->flags & 1) != 0) {
            s->timer_b = *tm;
            *tm = *tm + r->period;
        }
        if (s->hold == 0) {
            if (r->hold == 0) {
                next = 1;
            } else {
                s->hold = r->hold;
            }
        } else {
            s->hold = s->hold - 1;
            if (s->hold == 0) {
                next = 1;
            }
        }
        if (next != 0) {
            if ((r->flags & 0x80) != 0) {
                task_end(work);
                return;
            }
            s->rec = (TimedRec *)((Uint8 *)r + 0x4C);
        }
    }
    s->timer_a = s->timer_a - DAT_8c200df4;
    s->timer_b = s->timer_b - DAT_8c200df4;
}

/* 8C0AE4EC: makes a timed sequence (timed_seq_step, 0x10 bytes, no list): its kind, its first record rec */
void timed_seq_make(Uint8 kind, TimedRec *rec)
{
    TimedSeq *s = task_create(timed_seq_step, 0, 0x10, 0);

    if (s != 0) {
        s->state = 0;
        s->kind = kind;
        s->rec = rec;
    }
}
