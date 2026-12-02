/* boss2_swing.h: a swinging piece of the second boss's wave (match/src/boss2_swing.c): a part (part_a_make, 0x18 bytes
   of track at its extra) that swings across on a circle (radius, centre, the angle at its spin) while it falls at its
   fall speed, turned about Y by its speed across. Made by boss2_swing_make from a spec, updated by boss2_swing_update. */
#ifndef BOSS2_SWING_H
#define BOSS2_SWING_H

#include "sdk.h"
#include "part.h"

/* the piece's track block (the room at +0x78 of the part) */
typedef struct Boss2SwingTrack {
    Float cx;                       /* +0x00: the centre across (spec +0x18) */
    Float radius;                   /* +0x04: the swing's radius (spec +0x1C) */
    Float fall;                     /* +0x08: its fall a frame (spec +0x20) */
    Sint32 angle;                   /* +0x0C: the swing's angle (spec +0x39 << 8) */
    Sint32 spin;                    /* +0x10: the angle's step a frame (spec +0x3A << 8) */
    Sint32 clock;                   /* +0x14: counts the spin; at 0x8000 it goes back to 0 and the angle keeps its top byte */
} Boss2SwingTrack;

Sint32 boss2_swing_update(void *work);             /* 8C0AAACC */
void boss2_swing_init(PartA *w, Sint32 *spec);    /* 8C0AABC4 */
PartA *boss2_swing_make(Sint32 *spec);             /* 8C0AAC5C */

#endif
