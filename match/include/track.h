/* track.h: a track, a list of steps (value, hold) played one after another, a step per hold frame (match/src/track.c).
   Used by the enemy bullets (bullet.c, at +0x3C of their work) and the bullet effects. */
#ifndef TRACK_H
#define TRACK_H

#include "sdk.h"

/* one step of a track's table: 8 bytes */
typedef struct TrackStep {
    Sint32 value;                   /* +0x00: the value the track holds during the step */
    Uint32 hold_flags;              /* +0x04: bit 31 ends the track at this step, bit 30 starts it again at step 0,
                                       the low 16 bits are the frames the step is held */
} TrackStep;

/* a track's state: 0xC bytes, in the work of the task that uses it */
typedef struct Track {
    TrackStep *steps;               /* +0x00: the table (track_start's argument) */
    Sint32 value;                   /* +0x04: the current step's value */
    Uint16 index;                   /* +0x08: the current step */
    Uint16 hold;                    /* +0x0A: frames left in the current step */
} Track;

void track_start(Track *tr, TrackStep *steps);
Sint32 track_step(Track *tr);

#endif
