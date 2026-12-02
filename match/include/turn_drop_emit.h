/* turn_drop_emit.h: the emitter of turning drops (match/src/turn_drop_emit.c). Its work (0x4C bytes) keeps the frames
   and the side, and holds the init record of each drop it makes (at +0x0C, 0x3C bytes: part_c_make's src). */
#ifndef TURN_DROP_EMIT_H
#define TURN_DROP_EMIT_H

#include "sdk.h"
#include "part.h"

typedef struct TurnEmit {
    Uint16 frame;                   /* +0x00: the spawn cycles so far (21 ends it) */
    Uint16 count;                   /* +0x02: the frames of the current 17-frame cycle */
    Uint8 side;                     /* +0x04: the side: the drops' kind, flipped after each group of 7 cycles */
    Uint8 cycle;                    /* +0x05: the cycle in its group: 0 to 2 spawn two drops, 3 to 6 wait */
    Float spawn_x;                  /* +0x08: 20: the x a drop is made at (the other drop has -x) */
    Float init_x;                   /* +0x0C: the drop's init record (part_c_make's src): its place, x, y, z */
    Float init_y;                   /* +0x10: 40 */
    Float init_z;                   /* +0x14: 0 */
    Sint32 unk_18;                  /* +0x18: 0 */
    Sint32 unk_1c;                  /* +0x1C: 0x8000 */
    Sint32 unk_20;                  /* +0x20: 0 */
    Float vel_x;                    /* +0x24: 0: the drop's speed (its record +0x18) */
    Float vel_y;                    /* +0x28: -0.5: it falls */
    Float vel_z;                    /* +0x2C: 0 */
    Uint8 unk_30[0x14];             /* +0x30 .. +0x43 */
    Uint8 kind;                     /* +0x44: the drop's kind (its record +0x38): the side */
    Uint8 unk_45[7];                /* +0x45 .. +0x4B */
} TurnEmit;

PartC *turn_drop_make(Sint32 *src);             /* 8C0AE274 */
void turn_drop_emit_step(void *work);           /* 8C0AE2C0 */
TurnEmit *turn_drop_emit_make(void);            /* 8C0AE354 (not in functions.tsv: found by its callers' task) */

#endif
