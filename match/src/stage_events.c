/* stage_events.c: the stage's timed events: a task (list 3) at a table of records, each due at a stage position
   (stage_pos, the scripts' position). stage_event_check says what the record at the task's place does now (0: not
   yet, else the records to go on, and the value of a record that is due and has a routine runs it and watches its
   work); stage_events_update walks on through the table, and ends at a record with the end flag */
#include "sdk.h"
#include "task.h"
#include "watch.h"
#include "stage_events.h"

extern Float stage_pos;                             /* 8C1E7D64: the stage's position */
extern Uint8 DAT_8c1ffde4[4];                       /* 8C1FFDE4: the watch counts (watch.c) */
extern void task_end(void *work);

/* 8C09077C: the record at the work's place: its value, from its flags and due position */
Uint32 stage_event_check(EventWork *w)
{
    EventRec *r = w->rec;
    Uint16 flags = r->flags;
    void *res;

    if ((flags & 1) == 0 || stage_pos <= (Float)r->pos) {
        if ((flags & 2) != 0 && (Float)r->pos < stage_pos) {
            return r->kind;
        }
        if (((flags & 4) == 0 || w->frames < r->pos) && ((flags & 0x2000) == 0 || w->frames_all < r->pos)) {
            if ((flags & 8) != 0 && r->pos <= w->frames) {
                return r->kind;
            }
            if ((flags & 0x1000) != 0 && r->pos <= w->frames_all) {
                return r->kind;
            }
            if ((flags & 0x80) == 0 || DAT_8c1ffde4[(flags >> 4) & 3] != 0) {
                return 0;
            }
        }
    }
    if (r->fn != 0) {
        res = (*r->fn)(r->data);
        if ((flags & 0x800) != 0) {
            watch_add((flags >> 8) & 3, res);
        }
    }
    return r->step;
}

/* 8C090890: the events' task: while the record at its place is due, it runs on to the next (its step's records
   on, its frame count back to 0); a record with the end flag ends the task. When none is due, its counts go up */
void stage_events_update(void *work)
{
    EventWork *w = work;
    Uint32 n;

    n = stage_event_check(w);
    for (;;) {
        if (n == 0) {
            w->frames = w->frames + 1;
            w->frames_all = w->frames_all + 1;
            return;
        }
        if ((w->rec->flags & 0x8000) != 0) {
            break;
        }
        w->frames = 0;
        w->rec = (EventRec *)((Uint8 *)w->rec + n * 0x4C);
        n = stage_event_check(w);
    }
    task_end(w);
}

/* 8C0908FC: makes the events' task (list 3, work 0x10) at the first record of a table */
void stage_events_create(EventRec *rec)
{
    EventWork *w;

    w = task_create(stage_events_update, 0, 0x10, 3);
    if (w != 0) {
        w->unk_00 = 0;
        w->frames = 0;
        w->frames_all = 0;
        w->rec = rec;
    }
}
