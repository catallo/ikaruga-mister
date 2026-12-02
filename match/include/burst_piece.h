/* burst_piece.h: a burst piece (match/src/burst_piece.c): the part FUN_8c0c4d6c makes from a burst timer's record (task
   8C0C456C, draw burst_piece_draw 8C0C42C4, list 3, work 0x104): it swings from side to side on its way in, fires bolts,
   sheds debris, and when its hit points are gone it bursts (piece_end_burst), makes a new ring (ring11_make) and ends. */
#ifndef BURST_PIECE_H
#define BURST_PIECE_H

#include "sdk.h"
#include "collide.h"

/* a burst piece's work (0x104 bytes, its task header before it) */
typedef struct BurstPiece {
    Uint8 dead;                     /* +0x00: the draw's result (obj_model_draw_motion; not 0 when it is not shown) */
    Uint8 pad_01[3];
    NJS_POINT3 pos;                 /* +0x04: its place */
    Float vx;                       /* +0x10: the step in x this frame */
    Float vy;                       /* +0x14: its fall (state 2 past stage position 13750: up by 0.00675 a frame, added to y) */
    Uint8 pad_18[8];
    Sint32 turn_y;                  /* +0x20: its turn about Y (the draw's njRotateY) */
    Sint32 spin;                    /* +0x24: its turn about Z: spin_base less 1024 times cos of the swing, negated on side 1 */
    HitObj hit;                     /* +0x28: its hit object (part_make; its team at +0x2A) */
    Uint8 state;                    /* +0x68: 0 swings in, 1 settles, 2 and on nothing */
    Uint8 flags;                    /* +0x69: bit 0: the other side (the swing and spin negated); from the record's +0x39 */
    Uint8 firing;                   /* +0x6A: 1 once it is in (bolts and the draw's hit list) */
    Uint8 arrived;                  /* +0x6B: 1 when state 0 ends */
    Uint8 done;                     /* +0x6C: the motion is done (motion_step) */
    Uint8 motion;                   /* +0x6D: the model's motion */
    Uint8 mflags;                   /* +0x6E: motion_step's flags */
    Uint8 pad_6f;
    Float frame;                    /* +0x70: the motion's frame */
    Sint8 port;                     /* +0x74: a sound port (snd_shot_play 0x100), -1 none */
    Uint8 pad_75;
    Uint16 unk_76;                  /* +0x76: 0 when state 1 ends */
    Float amp;                      /* +0x78: the swing's size (40 at make; down by 0.5 a frame to 15) */
    Uint8 tick;                     /* +0x7C: frames firing (the bolts go on odd ones) */
    Uint8 pad_7d[3];
    Sint32 fire_angle;              /* +0x80: the bolts' angle (0x2000 at make; up by 0x200 a volley) */
    Sint32 unk_84;                  /* +0x84: 0 at make */
    Sint32 swing;                   /* +0x88: the swing's angle (0x4000 at make; up by 0x160 a frame) */
    Sint32 angle;                   /* +0x8C: the entry's angle (state 0: up by 0xC0 to 0x4000; state 1: up by 0x80 to 0x8000) */
    Sint32 spin_base;               /* +0x90: the spin's base (state 0: the entry's turn) */
    NJS_POINT3 pts[4];              /* +0x94: the debris places (two, by the swing's side) and the bolts' two (+0xAC, +0xB8) */
    Uint8 extra[0x40];              /* +0xC4: the room past the points (the next ring's record) */
} BurstPiece;

void burst_piece_update(void *work);                /* 8C0C456C */

#endif
