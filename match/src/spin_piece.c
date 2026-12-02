/* spin_piece.c: a spinning piece's update (set by spin_piece_make in bounce.c). Its turn about Y (+0x20) takes its
   spin, the word its extra room holds (the pointer at +0xF0): all of it when the stage setting DAT_8c174e18 is not 0,
   half of it else. Then the piece moves on as piece_move does (a tail call). */
#include "sdk.h"
#include "shot_fly.h"
#include "spin_piece.h"

extern Uint8 DAT_8c174e18;              /* 8C174E18: the stage setting (0 to 2) */

/* 8C0A7B9C: a spinning piece's update */
Sint32 spin_piece_update(void *work)
{
    Uint8 *p = work;
    Sint32 *spin = *(Sint32 **)(p + 0xF0);

    if (DAT_8c174e18 != 0) {
        *(Sint32 *)(p + 0x20) += *spin;
    } else {
        *(Sint32 *)(p + 0x20) += *spin >> 1;
    }
    return piece_move(p);
}
