/* mode11_events.c: scene 11's script calls this: it starts the stage events' task (stage_events_create) on the table of
   records at 8C1160E4 */
#include "sdk.h"
#include "stage_events.h"

extern Uint8 DAT_8c1160e4[];                        /* 8C1160E4: the scene 11 events table (data, not named here) */

/* 8C0D5114: the scene 11 events: stage_events_create on the table at 8C1160E4 */
void mode11_events(void)
{
    stage_events_create((EventRec *)DAT_8c1160e4);
}
