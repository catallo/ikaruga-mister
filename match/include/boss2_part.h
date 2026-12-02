/* boss2_part.h: a part of the second boss with a model and two sounds (match/src/boss2_part.c): a Part (part.h's
   first 0x68 bytes, made by part_make) whose own fields follow, its track block at +0x84 (the room past the work),
   and its mover at +0x80. Made by boss2_part_make (task boss2_part_update, draw boss2_part_draw, work 0x88 + extra, list 3). */
#ifndef BOSS2_PART_H
#define BOSS2_PART_H

#include "sdk.h"
#include "part.h"

/* the track block (+0x84 of the part, at +0x88 of the work's room): the mover counts its frames against these */
typedef struct Boss2PartTrack {
    Uint16 total;                   /* +0x00: the frames of the whole track (from the spec's +0x3D) */
    Uint16 fade_at;                 /* +0x02: the frame the one-shot sound is faded (spec +0x3E) */
    Uint16 frame;                   /* +0x04: the frame counter, up by 1 each call */
    Uint16 timer;                   /* +0x06: the frames of the current phase */
    Uint16 hold0;                   /* +0x08: the first phase's length (spec +0x39) */
    Uint16 hold1;                   /* +0x0A: the second phase's length (spec +0x3B) */
} Boss2PartTrack;

typedef struct Boss2Part {
    Part p;                         /* +0x00: the common part (culled, place, velocity, angles, hit object) */
    Uint8 mflags;                   /* +0x68: motion_step's flags (1 at creation, 0 while the track runs, 2 when it winds down) */
    Uint8 phase;                    /* +0x69: the track's phase: 0 holds, 1 slows its x speed, 2 rises and drifts */
    Uint8 motion;                   /* +0x6A: the motion number (0, 1 near the end) */
    Uint8 unk_6b;                   /* +0x6B: 0; -0x80 once wound down (given to lbeam_make_half) */
    Float frame;                    /* +0x6C: the motion's frame (motion_step) */
    Sint8 shot_port;                /* +0x70: the one-shot sound's port (-1 none) */
    Sint8 midi_port;                /* +0x71: the MIDI sound's port (-1 none) */
    Uint8 unk_72[2];
    NJS_POINT3 place;               /* +0x74: the point the part's model sits at (boss2_part_point) */
    Sint32 (*step)(void *work);     /* +0x80: the mover, called each frame: not 0 ends the part */
    Boss2PartTrack *track;          /* +0x84: the track block, at +0x88 of the work */
} Boss2Part;

void boss2_part_end(void *work);                   /* 8C0AA548 */
void boss2_part_point(Boss2Part *w);               /* 8C0AA424 */
void boss2_part_draw(void *work);                  /* 8C0AA360 */
void boss2_part_update(void *work);                /* 8C0AA484 */
Boss2Part *boss2_part_make(Sint32 *spec, Uint32 extra);   /* 8C0AA570 */
Sint32 boss2_part_track(void *work);               /* 8C0AA614 */

#endif
