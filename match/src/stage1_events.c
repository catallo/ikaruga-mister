/* stage1_events.c: stage 1's script calls these five to start the stage events' task (stage_events_create) on
   each section's table of records (8C0E1998, 8C0E2E14, 8C0E4BC4, 8C0E5590, 8C0E64B4). */
#include "sdk.h"
#include "stage_events.h"
#include "stage1_events.h"

extern EventRec DAT_8c0e1998[];                     /* 8C0E1998: the first section's records */
extern EventRec DAT_8c0e2e14[];                     /* 8C0E2E14 */
extern EventRec DAT_8c0e4bc4[];                     /* 8C0E4BC4 */
extern EventRec DAT_8c0e5590[];                     /* 8C0E5590 */
extern EventRec DAT_8c0e64b4[];                     /* 8C0E64B4 */

/* 8C099700: the events of stage 1's first table (script call at 8C0E0F28) */
void stage1_events_a(void)
{
    stage_events_create(DAT_8c0e1998);
}

/* 8C099710: the second table (script call at 8C0E0FC0) */
void stage1_events_b(void)
{
    stage_events_create(DAT_8c0e2e14);
}

/* 8C099720: the third table (script call at 8C0E1100) */
void stage1_events_c(void)
{
    stage_events_create(DAT_8c0e4bc4);
}

/* 8C099730: the fourth table (script call at 8C0E115C) */
void stage1_events_d(void)
{
    stage_events_create(DAT_8c0e5590);
}

/* 8C099740: the fifth table (script call at 8C0E1170, stage place 3650) */
void stage1_events_e(void)
{
    stage_events_create(DAT_8c0e64b4);
}
