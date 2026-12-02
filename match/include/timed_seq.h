/* timed_seq.h: a timed sequence of records (match/src/timed_seq.c): a task that walks a list of 0x4C-byte records, each
   calling its routine every period of its timer, and ends after the last. */
#ifndef TIMED_SEQ_H
#define TIMED_SEQ_H

#include "sdk.h"

typedef struct TimedRec {
    Uint8 flags;                    /* +0x00: bit 0: its events count the timer at +4 of the sequence (else +8); bit 7: the last */
    Uint8 hold;                     /* +0x01: the events of this record before the next (0: one) */
    Uint16 unk_02;
    Float period;                   /* +0x04: the timer's period */
    void (*fn)(void *arg);          /* +0x08: called on each event, with the record's +0x0C */
    Uint8 arg[0x40];                /* +0x0C: what fn is given; its float at +0x10 (arg+4) is moved by the timer */
} TimedRec;

typedef struct TimedSeq {
    Uint8 kind;                     /* +0x00: the caller's kind */
    Uint8 state;                    /* +0x01: 0 made, 1 running (then ended) */
    Uint8 hold;                     /* +0x02: the events left to the record's hold */
    Uint8 unk_03;
    Float timer_a;                  /* +0x04: the timer the records with flag bit 0 count */
    Float timer_b;                  /* +0x08: the other timer */
    TimedRec *rec;                  /* +0x0C: the record now */
} TimedSeq;

void timed_seq_step(void *work);                        /* 8C0AE3DC */
void timed_seq_make(Uint8 kind, TimedRec *rec);         /* 8C0AE4EC */

#endif
