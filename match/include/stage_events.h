/* stage_events.h: the stage's timed events (match/src/stage_events.c): a task (stage_events_create, list 3) that
   walks a table of records by the stage's position, each record's flags saying when it comes up; a record may run
   a routine whose work is watched (watch.h) */
#ifndef STAGE_EVENTS_H
#define STAGE_EVENTS_H

#include "sdk.h"

/* one record of the table: 0x4C bytes */
typedef struct EventRec {
    Uint16 flags;                   /* +0x00: bit 0: the record waits for pos (below); bit 1: due once the stage is past
                                       pos (returns kind); bit 2: due while frames is below pos; bit 3: due once it
                                       is; 0x1000 and 0x2000: the same against frames_all; 0x80: waits for the watch
                                       list (flags >> 4 & 3) to be empty; 0x800: its routine's work is watched in the
                                       list (flags >> 8 & 3); 0x8000: the task ends at it */
    Uint8 step;                     /* +0x02: the value returned once the record has run: the records to go on (the
                                       halfword at +2's low byte, as the game reads it) */
    Uint8 kind;                     /* +0x03: the value the probe returns when its test holds (the high byte) */
    Sint32 pos;                     /* +0x04: the stage position it is due at (an int, compared as a float) */
    void *(*fn)(void *data);        /* +0x08: a routine run when the record is due (0: none); its result is watched
                                       when bit 0x800 is set */
    Uint8 data[0x40 - 0x0C];        /* +0x0C: what the routine takes (&data) */
} EventRec;

/* the stage events' work: 0x10 bytes, after its task header */
typedef struct EventWork {
    Uint8 unk_00;
    Uint8 pad[3];
    Sint32 frames;                  /* +0x04: frames since the last record ran */
    Sint32 frames_all;              /* +0x08: frames since the start */
    EventRec *rec;                  /* +0x0C: the record it is at */
} EventWork;

Uint32 stage_event_check(EventWork *w);
void stage_events_update(void *work);
void stage_events_create(EventRec *rec);

#endif
