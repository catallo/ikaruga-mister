/* demo.h: the attract's demonstration play (match/src/demo.c): its header and the stream of pad bytes that play
   each player's ship. The stream is run-length coded: a byte with bit 7 set is one frame of the other seven
   bits; else a byte is a run's length and the next is the byte held for that many frames. The state is kept in
   the stage's state at +0x50 to +0x5B (8C1E7D74-8C1E7D7F), and the player's direction bytes are player_dir_q. */
#ifndef DEMO_H
#define DEMO_H

#include "sdk.h"

/* the header of a demonstration, as demo_start reads it: five words, then the stream */
typedef struct DemoHead {
    Uint32 settings;                /* +0x00: word 0, the byte: stage_state's setting 8C174E18 */
    Uint32 stock;                   /* +0x04: word 1, the byte: the player-stock setting 8C174E1C */
    Uint32 seed;                    /* +0x08: the random seed (rand_seed_set) */
    Uint32 flags;                   /* +0x0C: 8C174E04 */
    Uint32 length;                  /* +0x10: the stream's length in bytes */
} DemoHead;

void demo_start(DemoHead *d);                   /* 8C08674C: the demonstration begins */
void demo_input(Uint32 pl);                     /* 8C0867A4: the next pad byte of player pl, into player_dir_q */

#endif
