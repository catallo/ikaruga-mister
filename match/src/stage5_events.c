/* stage5_events.c: stage 5's timed events, started from its script (work/script_st5.txt): its records at 8C0F7A08 are
   made into the stage events task (stage_events.c) */
#include "sdk.h"
#include "stage_events.h"

extern EventRec DAT_8c0f7a08[];         /* 8C0F7A08: stage 5's event records */

/* 8C0C5048: starts stage 5's events */
void stage5_events_start(void)
{
    stage_events_create(DAT_8c0f7a08);
}
