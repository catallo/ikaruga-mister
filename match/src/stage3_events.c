/* stage3_events.c: stage 3's script calls these two to start the stage events' task (stage_events_create) on its two
   tables of records (8C0F2FF8, 8C0F3090). */
#include "sdk.h"
#include "stage_events.h"
#include "stage3_events.h"
#include "timed_seq.h"

#define SCROLL_SPEED (*(Float *)0x8C200DF4)     /* 8C200DF4: the scroll speed, a frame's rise (not named yet) */

extern EventRec DAT_8c0f2ff8[];                     /* 8C0F2FF8: the first table */
extern EventRec DAT_8c0f3090[];                     /* 8C0F3090: the second table */

/* 8C0B1E40: a stage event's routine (record 0 of the stage 3 table at 8C0F3090): the scroll speed is set to -1, then
   timed sequences of kinds 0 and 1 start on the records at 8C0EEC58 and 8C0EF58C */
void timed_seq_fast_start(void)
{
    SCROLL_SPEED = -1.0f;
    timed_seq_make(0, (TimedRec *)0x8C0EEC58);
    timed_seq_make(1, (TimedRec *)0x8C0EF58C);
}

/* 8C0B1E74: a stage event's routine (record 0 of the stage 3 table at 8C0F2FF8): the scroll speed is set to -0.1, then
   timed sequences of kinds 0 to 3 start on the records at 8C0F159C, 8C0F1718, 8C0F1978 and 8C0F1AA8 */
void timed_seq_slow_start(void)
{
    SCROLL_SPEED = -0.1f;
    timed_seq_make(0, (TimedRec *)0x8C0F159C);
    timed_seq_make(1, (TimedRec *)0x8C0F1718);
    timed_seq_make(2, (TimedRec *)0x8C0F1978);
    timed_seq_make(3, (TimedRec *)0x8C0F1AA8);
}

/* 8C0B3B40: the events of the first table (script call at 8C0EE548) */
void stage3_events_a(void)
{
    stage_events_create(DAT_8c0f2ff8);
}

/* 8C0B3B50: the events of the second table (script call at 8C0EE5C4) */
void stage3_events_b(void)
{
    stage_events_create(DAT_8c0f3090);
}
