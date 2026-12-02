/* loop_wrap.c: a position along a motion's run of frames, stepped by a speed: at the run's end it either stops there
   and says so (flag bit 0 clear), or wraps back by the run's length (bit 0 set). The run is the motion's frame count
   (at +4 of its entry in the table at 8C114274) less one. */
#include "sdk.h"

extern Sint32 *PTR_8c114274[];      /* 8C114274: the motions' entries, by kind (the frame count at +4) */

/* 8C0C5058: steps *pos by speed along kind's run; returns 1 when it has come to the end and stops there (flags bit 0 clear),
   else wraps it back by the run's length and returns 0 */
Uint32 loop_wrap_step(Float speed, Uint8 flags, Sint32 kind, Float *pos)
{
    Uint32 ended = 0;
    Float len = (Float)PTR_8c114274[kind][1];
    Float end;
    Float p;

    if (len < 0.0f) {
        len = len + 4294967296.0f;
    }
    end = len - 1.0f;
    p = *pos + speed;
    if (end <= p) {
        if (flags & 1) {
            p = p - end;
        } else {
            ended = 1;
            p = end;
        }
    }
    *pos = p;
    return ended;
}
