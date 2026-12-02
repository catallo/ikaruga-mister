/* ship_emit.h: the sparks a ship gives off (match/src/ship_emit.c): a sequence task made at a ship (ship_seq_create)
   that, for about 17 steps, throws a spark from the ship's side (ship_emit_one: an aimed bolt and a piece). */
#ifndef SHIP_EMIT_H
#define SHIP_EMIT_H

#include "sdk.h"

/* a sequence's work: 8 bytes after the task header (ship_seq_create), list 4 */
typedef struct ShipSeq {
    Uint8 *ship;                    /* +0x00: the ship's work (the ship's task header's dead byte is at -0x17) */
    Uint8 state;                    /* +0x04: 0 starts, 1 waits (65 steps), 2 throws sparks, then the end */
    Uint8 count;                    /* +0x05: the step within the state */
    Sint8 side;                     /* +0x06: the side of the ship the sparks come from (0 left, else right) */
    Sint8 n;                        /* +0x07: the point of the ship's trail the spark starts at (+8, 12 bytes each) */
} ShipSeq;

/* a spark part of a ship's effects: a block of 0x80 bytes, at work + 0x14 (ship_part_a_update) or work + 0x94
   (ship_part_b_update), with two parts, k = 0 left and 1 right */
typedef struct FxPart {
    Uint8 state[2];                 /* +0x00: 0 unused, 1 counts on a step, 2 moves, then 3 after the burst */
    Uint16 count[2];                /* +0x02: frames in state 2 */
    NJS_POINT3 pos[2];              /* +0x08: its place */
    NJS_POINT3 vel[2];              /* +0x20: its velocity, added to pos a frame */
    Sint32 spin[2][3];              /* +0x38: three spins, each up a frame by its step */
    NJS_POINT3 bullet[2];           /* +0x50: where its bullets are made */
    NJS_POINT3 burst[2];            /* +0x68: where its burst and sound are */
} FxPart;

void ship_glow_draw(Uint8 *ship, Uint32 side);
void ship_draw(Uint8 *ship);
void ship_trail_calc(Uint8 *ship);
void ship_debris_emit(Float speed, Uint8 *ship, Uint32 side);
void ship_flash_burst(Uint8 *ship, Uint32 n);
void ship_part_a_update(Uint8 *work, Uint8 k);
void ship_part_b_update(Uint8 *work, Uint8 k);

void ship_emit_one(Float speed, Uint8 *ship, Uint8 side, Sint32 n);
void ship_seq_create(Uint8 *ship, Sint32 side, Sint32 n);
void ship_seq_update(void *work);
void ship_seq_draw(void *work);

#endif
