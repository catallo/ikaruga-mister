/* boss2_shot.h: the second boss's spiral shots (match/src/boss2_shot.c): a shot with a model (shot_model_make, extra
   0x28: its block at +0x184) that goes from its spec's place along a curve to the spec's target, turns to aim at the
   ship, then flies on past the field's edge. Made by boss2_shot_make (task shot_model_update, list 3) with two
   spirals (spiral_make); its update boss2_shot_update is at +0x17C. */
#ifndef BOSS2_SHOT_H
#define BOSS2_SHOT_H

#include "sdk.h"
#include "part.h"

/* the shot's block (+0x184 of the shot's work, pointed to by +0x180) */
typedef struct Boss2ShotBlock {
    Uint8 state;                    /* +0x00: 0 waits (then lbeam and a sound), 1 is shot out (fires at frame 0x9C), 2 and on: the fly */
    Uint8 unk_01;
    Uint16 frame;                   /* +0x02: the frames since it was made */
    Sint32 vang;                    /* +0x04: how much its angle turns a frame (+-2, up to 48) */
    Sint32 curve;                   /* +0x08: the curve's angle (0 to 0x8000): njCos of it gives the mix of start and target */
    Uint16 life;                    /* +0x0C: the frames since it was made (set from the maker's time) */
    Uint8 unk_0e[2];
    NJS_POINT3 start;               /* +0x10: the place it was made at */
    NJS_POINT3 target;              /* +0x1C: the spec's target (the spec's +0x18, +0x1C, +0x20) */
} Boss2ShotBlock;

typedef struct Boss2Shot {
    Part p;                         /* +0x00: the common part (its place +4, velocity +0x10, angle +0x20, hit +0x28) */
    Sint8 shot_port;                /* +0x68: the one-shot sound's port (-1 none) */
    Sint8 midi_port;                /* +0x69: the MIDI sound's port */
    Uint8 unk_6a;
    Uint8 phase;                    /* +0x6B: 0 curves to the target, 1 turns to the ship, 2 flies on */
    Uint8 unk_6c;
    Uint8 flag_6d;                  /* +0x6D: 0, or 0x80 once it is shot out */
    Uint8 unk_6e[0x12];
    Sint32 *spec;                   /* +0x80: the spec the part was made from (its place is read through it) */
    Uint8 unk_84[4];
    NJS_POINT3 snd_pos;             /* +0x88: where its sounds are */
    Uint8 unk_94[0x17C - 0x94];
    Sint32 (*step)(void *work);     /* +0x17C: its update (boss2_shot_update) */
    Boss2ShotBlock *blk;            /* +0x180: its block (+0x184) */
} Boss2Shot;

Sint32 boss2_shot_update(void *work);                 /* 8C0A9F44 */
Boss2Shot *boss2_shot_make(Sint32 *spec, Sint16 time);   /* 8C0AA244 */

#endif
