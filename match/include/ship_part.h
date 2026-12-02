/* ship_part.h: a part that flies from a ship (match/src/ship_part.c): a part C whose step is 8C0A7D50 and whose
   extra room holds its speed, the ship it was made for (its place at the time) and its owner */
#ifndef SHIP_PART_H
#define SHIP_PART_H

#include "sdk.h"
#include "part.h"

/* the part's extra room (0x24 bytes after its 0x78 work) */
typedef struct ShipPartExtra {
    Uint8 released;                 /* +0x00: 0 while the part is held to its ship; 1 once let go (its owner's task has
                                       ended, or it has flown past 0x102 frames in state 2): then it ends when culled */
    Uint8 ship;                     /* +0x01: the ship's index (aim_player_index of the part's place) */
    Uint16 timer;                   /* +0x02: frames counted in the state (a wisp is made at 16) */
    Uint16 frames;                  /* +0x04: the byte the caller gives at its +0x39: the frames in state 0 */
    Sint32 turn;                    /* +0x08: the turn step (aim_turn's): up by 8 to 0x120 in state 1, down by 16 in state 2 */
    Uint16 wobble;                  /* +0x0C: its angle: 0x100 more a frame; the speed wobbles with its cosine */
    Uint16 unk_0e;
    Float speed;                    /* +0x10: 0.75 when made, then 0.625 + 0.125 * cos(wobble): the speed it flies at */
    Float ship_pos[3];              /* +0x14: the ship's place (x, y, z), lerped toward the ship's each frame */
    void *owner;                    /* +0x20: the work of the task that made it (0: none); its task ending lets it go */
} ShipPartExtra;

Sint32 ship_part_step(void *work);              /* 8C0A7D50 */
Sint32 part_b_spin_step(void *work);            /* 8C0A8064 */
PartC *ship_part_make(Uint8 *src, void *owner);

#endif
