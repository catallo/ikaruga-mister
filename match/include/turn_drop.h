/* turn_drop.h: a drop that turns toward the ship and sails across (match/src/turn_drop.c). Its extra (+0x74) is a
   TurnFx: the side it turns to, a count, a float. */
#ifndef TURN_DROP_H
#define TURN_DROP_H

#include "sdk.h"
#include "part.h"

typedef struct TurnFx {
    Uint8 dir;                      /* +0x00: 0 when the drop is to the right of the ship (it turns -0x800 a frame), else 1 */
    Uint8 unk_01;
    Uint16 count;                   /* +0x02: the frames of the turn (8) or of the speed up (20) */
    Float unk_04;                   /* +0x04: 0 (set when it turns; not read) */
} TurnFx;

Sint32 turn_drop_step(void *work);                              /* 8C0AE0E0 */

#endif
