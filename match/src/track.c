/* track.c: a track: steps of a table (value, hold), one after another; track_step is one frame of it */
#include "sdk.h"
#include "track.h"

/* 8C08B248: starts a track at its first step */
void track_start(Track *tr, TrackStep *steps)
{
    tr->steps = steps;
    tr->index = 0;
    tr->value = steps->value;
    tr->hold = (Uint16)steps->hold_flags;
}

/* 8C08B258: one frame of a track: holds the current step, or moves to the next one when its frames are gone;
   returns 1 when the track has ended (its step has bit 31), else 0 */
Sint32 track_step(Track *tr)
{
    Uint32 flags;
    Uint16 i;

    if (tr->hold == 0) {
        flags = tr->steps[tr->index].hold_flags;
        if (flags & 0x80000000) {
            return 1;
        }
        if (flags & 0x40000000) {
            i = 0;
        } else {
            i = tr->index + 1;
        }
        tr->index = i;
        tr->value = tr->steps[i].value;
        tr->hold = (Uint16)tr->steps[i].hold_flags;
    } else {
        tr->hold--;
    }
    return 0;
}
