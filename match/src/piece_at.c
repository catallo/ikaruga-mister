/* piece_at.c: a ring piece made at a point (piece_at.h): its task from ring_piece_task_make, its step 8C0C3538, its
   previous place at the point (the given work's +0x18 and +0x1C), its unk_18 0 and its spin's first word 0. */
#include "sdk.h"
#include "ring_piece.h"
#include "piece_at.h"

extern Sint32 FUN_8c0c3538(void *work);        /* 8C0C3538: a piece's step (not yet written: another range) */

/* 8C0C36E0: a ring piece made at the point in from (its x at +0x18, its y at +0x1C): a piece of 0x94 extra bytes, its
   step 8C0C3538, its previous place at that point, its unk_18 0, and its spin's first word 0. Returns it, or 0 */
RingPiece *piece_at_make(Uint8 *from)
{
    RingPiece *p = ring_piece_task_make(from, 0x94);

    if (p != 0) {
        p->step = FUN_8c0c3538;
        p->prev_x = *(Float *)(from + 0x18);
        p->prev_y = *(Float *)(from + 0x1C);
        p->unk_18 = 0.0f;
        *(Uint16 *)p->spin = 0;
    }
    return p;
}
