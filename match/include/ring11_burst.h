/* ring11_burst.h: a ring of eleven shots and its burst (match/src/ring11_burst.c): ring11_make makes the ring round an
   owner and the timer (burst_timer_make, with the record at the owner's +0xC4) that makes its piece after 60 frames
   (burst_piece_make); piece_end_burst is a piece's burst when it ends (its bullets, its spray, its chain). */
#ifndef RING11_BURST_H
#define RING11_BURST_H

#include "sdk.h"
#include "task.h"

/* a burst timer: its work (0x44 bytes, its task header before it): its frame count (a short, 60 ends it, and the piece
   is made from the record at +4), the record (0x40 bytes, copied from the owner's +0xC4) */
typedef struct BurstTimer {
    Sint16 frame;                   /* +0x00: the frames gone (0 at make) */
    Uint8 pad_02[2];
    Uint8 record[0x40];             /* +0x04: the record: the piece's data (from the owner's +0xC4); its team at +0x39 */
} BurstTimer;

void ring11_make(Uint8 *owner);                                     /* 8C0C4460 */
void burst_timer_update(void *work);                                /* 8C0C4394 */
void burst_timer_make(Uint8 *record);                               /* 8C0C43E0 */
void burst_piece_draw(void *work);                                  /* 8C0C42C4 */
void piece_end_burst(Sint32 unused, Uint8 *obj, NJS_POINT3 *pos, NJS_POINT3 *vel, Uint32 n, Float f);  /* 8C0C44F0 */

#endif
