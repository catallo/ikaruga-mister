/* stage2_events.c: the stage script's four starts of stage events (stage_events_create, a task that walks a table of
   records by the stage's position). Each is called by the stage 2 script at its own point (8C0E7C9C, 8C0E7D3C, 8C0E7D70,
   8C0E7D94): the table is the one at its address. */
#include "sdk.h"
#include "stage_events.h"

/* 8C0ABA88: starts the stage events of the table at 8C0E8B00 */
void stage2_events_a(void)
{
    stage_events_create((EventRec *)0x8C0E8B00);
}

/* 8C0ABA98: starts the stage events of the table at 8C0E9F30 */
void stage2_events_b(void)
{
    stage_events_create((EventRec *)0x8C0E9F30);
}

/* 8C0ABAA8: starts the stage events of the table at 8C0EA69C */
void stage2_events_c(void)
{
    stage_events_create((EventRec *)0x8C0EA69C);
}

/* 8C0ABAB8: starts the stage events of the table at 8C0EDC58 */
void stage2_events_d(void)
{
    stage_events_create((EventRec *)0x8C0EDC58);
}
