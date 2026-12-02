/* boss2_part_timed.c: a timed part of the second boss. boss2_part_timed_make makes a boss2 part (boss2_part_make, 12
   extra) whose mover is boss2_part_track, with its velocity across from the spec (+0x18, no speed up or depth) and its
   track block from the spec: the track's frames (+0x3D), the frame its one-shot sound fades (+0x3E, +0x3F), and the two
   holds (+0x39, +0x3A and +0x3B, +0x3C, as 16-bit numbers). */
#include "sdk.h"
#include "boss2_part.h"
#include "boss2_part_timed.h"

/* 8C0AA7D4: makes a timed part from the spec; returns it (0 when there is no room) */
Boss2Part *boss2_part_timed_make(Sint32 *spec)
{
    Uint8 *s = (Uint8 *)spec;
    Boss2Part *w = boss2_part_make(spec, 12);

    if (w != 0) {
        Boss2PartTrack *e;

        w->step = boss2_part_track;
        w->p.vel.x = *(Float *)(s + 0x18);
        w->p.vel.y = 0.0f;
        w->p.vel.z = 0.0f;
        e = w->track;
        e->timer = 0;
        e->hold0 = (Uint16)(s[0x39] << 8 | s[0x3A]);
        e->hold1 = (Uint16)(s[0x3B] << 8 | s[0x3C]);
        e->frame = 0;
        e->total = s[0x3D];
        e->fade_at = (Uint16)(s[0x3E] << 8 | s[0x3F]);
    }
    return w;
}
