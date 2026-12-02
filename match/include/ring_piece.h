/* ring_piece.h: the pieces of a ring of twelve (match/src/ring_piece.c): a piece flies out of the ring on a spin (its angle
   round the ring, its radius, its turn), and the ring makes twelve, a twelfth of a turn apart, and ends when they have all
   ended. A piece's work is 0x94 bytes, then its spin (0x18 bytes, or more: the ring's pieces are made with 0x18 extra). */
#ifndef RING_PIECE_H
#define RING_PIECE_H

#include "sdk.h"
#include "task.h"

/* a piece's spin: at its work +0x94 (its work's +0x90 points to it) */
typedef struct PieceSpin {
    Uint8 team;                     /* +0x00: the owner's team (the owner's byte at +0x39) */
    Uint8 pad_01[3];
    Sint32 angle;                   /* +0x04: its angle round the ring (0x10000 a turn); its place is from this and the radius */
    Uint16 timer;                   /* +0x08: a frame counter (0 at make) */
    Uint8 pad_0a[2];
    Sint32 turn;                    /* +0x0C: its turn (0x4000 at make, up by 0x400 in the step) */
    Float radius;                   /* +0x10: its radius round the ring (25 at make) */
    Sint32 count;                   /* +0x14: a counter (0 at make) */
} PieceSpin;

/* a shot piece's spin (the same place, at +0x94, for ring_piece_shoot's step): its timer, and its speed and z speed */
typedef struct PieceShot {
    Uint16 timer;                   /* +0x00: the frames (up to 60, then the phase moves on) */
    Uint8 pad_02[2];
    Sint32 speed;                   /* +0x04: how fast its x angle turns (up by 0x80 to 0x300 in phase 2; 0 at phase 3) */
    Float vel;                      /* +0x08: its z speed (up by 0.025 to 0.1 in phase 2; 0 at phase 3) */
} PieceShot;

/* a piece: its work (0x94 bytes, its task header before it) and its spin */
typedef struct RingPiece {
    Uint8 visible;                  /* +0x00: the draw's result (8C090118) */
    Uint8 pad_01[3];
    Float x, y, z;                  /* +0x04: its place (x and y from ring_piece_place, z from the step) */
    Float prev_x, prev_y;           /* +0x10: its place before the step (the difference is kept) */
    Float unk_18;                   /* +0x18: 0 at make */
    Sint32 rot_x, rot_y, rot_z;     /* +0x1C: its angles for the draw (rot_x plus 0x4000) */
    Uint8 hit[0x40];                /* +0x28: its hit object (part_make; its team at +0x2A) */
    Uint8 draw_done;                /* +0x68: 1 when its step has ended its flight (0 at make) */
    Uint8 state;                    /* +0x69: its state (1 when made by the task, 0 after ring_piece_make) */
    Uint8 phase;                    /* +0x6A: the phase of its step (0 at make) */
    Uint8 mode;                     /* +0x6B: its mode, passed to the draw (1 at make) */
    Float size;                     /* +0x6C: motion_last(0x20001, 1) at make */
    Float scale;                    /* +0x70: 1.0 at task make */
    NJS_POINT3 at;                  /* +0x74: the point the step gives a bolt or a wisp (8C0913E4 at its end) */
    NJS_POINT3 follow_at;           /* +0x80: the place its follow goes after (njCalcPointEx from the update's point) */
    Sint32 (*step)(void *work);     /* +0x8C: its step, run from the update (ring_piece_step at make) */
    PieceSpin *spin;                /* +0x90: its spin, at +0x94 */
} RingPiece;

/* a ring of twelve: its work (0x34 bytes, its task header before it): the count of its pieces still alive, and the
   twelve pieces (zero once ended) */
typedef struct Ring12 {
    Uint8 count;                    /* +0x00: the pieces still alive (12 at make) */
    Uint8 pad_01[3];
    RingPiece *piece[12];           /* +0x04: the pieces */
} Ring12;

void ring_piece_draw(void *work);                                   /* 8C0C2D30 */
void ring_piece_update(void *work);                                 /* 8C0C2E14 */
RingPiece *ring_piece_task_make(void *owner, Sint32 extra);         /* 8C0C3114 */
void ring_piece_place(RingPiece *p);                                /* 8C0C31A0 */
Sint32 ring_piece_step(void *work);                                 /* 8C0C31E4 */
RingPiece *ring_piece_make(Uint8 *owner, Sint32 angle);             /* 8C0C33D0 */
void ring12_update(void *work);                                      /* 8C0C3470 */
Ring12 *ring12_make(Uint8 *owner);                                  /* 8C0C34C8 */
Sint32 ring_piece_shoot(void *work);                                /* 8C0C3538 */

#endif
