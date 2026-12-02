/* drop_rain.c: the rain of drops (drop_part.c). drop_rain_make makes a rain task (its update drop_rain_update, list 3,
   work 0x50) which makes a drop every 12 frames from its place and sways that place from side to side; drop_seq_update
   waits for the watch slot, pauses 30 frames and then makes the rain, and ends after 1151 frames. */
#include "sdk.h"
#include "task.h"
#include "drop_part.h"
#include "drop_rain.h"
#include "watch.h"

extern Uint16 rand16(void);                                     /* 8C079530 (rand.c) */


/* 8C0ADE70: the rain's update. Every 12 frames: its place is the sway's x (the drop's y is 40), the phase is set
   (the first three drops of every six 0, else 1) and a drop falls from it (drop_fall). Each drop the sway moves 6.75
   while the drop count mod 24 is below 19 (a flip of direction at random, one in four), reflected at 20.25 and -20.25.
   Every third drop, once the parent has ended, the rain ends. The parent ended when its dying byte is set. */
void drop_rain_update(void *work)
{
    RainFx *r = work;
    Uint16 old;

    if (r->parent != 0 && ((Task *)r->parent - 1)->dying != 0) {
        r->parent = 0;
        r->end = 1;
    }
    old = r->tick;
    r->tick = old + 1;
    if (old == r->period) {
        r->tick = 0;
        r->spawn.x = r->sway;
        if (r->n % 6 < 3) {
            r->phase = 0;
        } else {
            r->phase = 1;
        }
        drop_fall((Sint32 *)&r->spawn);
        r->n = r->n + 1;
        if (r->n % 24 < 19) {
            if ((rand16() & 3) == 0) {
                r->dir = r->dir ^ 1;
            }
            if (r->dir != 0) {
                r->sway = r->sway - 6.75f;
                if (r->sway <= -20.25f) {
                    r->sway = -20.25f - r->sway;
                    r->sway = r->sway - 20.25f;
                    r->dir = 0;
                }
            } else {
                r->sway = r->sway + 6.75f;
                if (r->sway >= 20.25f) {
                    r->sway = r->sway - 20.25f;
                    r->sway = 20.25f - r->sway;
                    r->dir = 1;
                }
            }
        }
        if (r->n % 3 == 0 && r->end != 0) {
            task_end(work);
        }
    }
}

/* 8C0ADF98: makes a rain task for the parent (its update drop_rain_update, list 3, work 0x50): the period 12, the
   sway at 0, the drops from (0, 40, 0). Returns it, or 0 when there is no room */
void *drop_rain_make(void *parent)
{
    RainFx *r = task_create(drop_rain_update, 0, 0x50, 3);

    if (r != 0) {
        r->period = 12;
        r->tick = 0;
        r->n = 0;
        r->dir = 0;
        r->sway = 0.0f;
        r->parent = parent;
        r->end = 0;
        r->unk_20 = 0x8000;
        r->unk_1C = 0;
        r->unk_24 = 0;
        r->spawn.x = 0.0f;
        r->spawn.y = 40.0f;
        r->spawn.z = 0.0f;
        r->unk_28 = 0.0f;
        r->unk_2C = -0.5f;
        r->unk_30 = 0.0f;
        r->phase = 0;
    }
    return r;
}

/* 8C0AE020: the rain's sequence. Waiting while there is no watch slot 1 count (state 0), then while there is one
   (state 1: a pause of 30 frames); then it makes the rain (state 2) and is done (state 3). It ends after 1151 frames. */
void drop_seq_update(void *work)
{
    DropSeq *s = work;
    Uint16 f = s->frames;

    s->frames = f + 1;
    if (f > 0x47E) {
        task_end(work);
        return;
    }
    if (s->state == 0) {
        if (watch_count(1) != 0) {
            s->state = s->state + 1;
        }
    } else if (s->state == 1) {
        if (watch_count(1) == 0) {
            s->wait = 30;
            s->state = s->state + 1;
        }
    } else if (s->state == 2) {
        s->wait = s->wait - 1;
        if (s->wait == 0) {
            drop_rain_make(work);
            s->state = s->state + 1;
        }
    }
}

/* 8C0AE0B4: a stage event's routine (record 1 of the stage 3 table at 8C0F3090, due at once): makes a rain sequence
   (drop_seq_update, list 3, work 4): state 0 and frames 0. Returns it, or 0 when there is no room */
DropSeq *drop_seq_make(void)
{
    DropSeq *s = task_create(drop_seq_update, 0, sizeof(DropSeq), 3);

    if (s != 0) {
        s->state = 0;
        s->frames = 0;
    }
    return s;
}
