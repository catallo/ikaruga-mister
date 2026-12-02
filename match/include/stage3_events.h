/* stage3_events.h: stage 3's script calls these two to start the stage events' task on each table (match/src/stage3_events.c) */
#ifndef STAGE3_EVENTS_H
#define STAGE3_EVENTS_H

void timed_seq_fast_start(void);        /* 8C0B1E40 */
void timed_seq_slow_start(void);        /* 8C0B1E74 */
void stage3_events_a(void);             /* 8C0B3B40 */
void stage3_events_b(void);             /* 8C0B3B50 */

#endif
