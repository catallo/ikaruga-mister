/* chain.h: the chain of the ring (match/src/chain.c): fourteen segments, each a box of four points that turns about the
   owner's place by its own angle (i times 0x1249), and an outline box of eight points turned by the owner's turn. The
   chain is a task (chain_update, no draw, work 0x36C, list 1) on the owner (RingOwner, hub.h). */
#ifndef CHAIN_H
#define CHAIN_H

#include "sdk.h"
#include "collide.h"
#include "hub.h"

/* a chain's work: 0x36C bytes, with its task header before it */
typedef struct Chain {
    RingOwner *owner;               /* +0x00: the ring's owner: its place (+0x54), on (+0x14), turn (+0x1C) */
    Float seg_pts[14][8];           /* +0x04: each segment's four points (x, y pairs), from the table 8C0F3754 */
    HitBox seg_box[14];             /* +0x1C4: each segment's box (box_init; area_rotate by its angle) */
    Float outline_pts[16];          /* +0x314: the outline's eight points (x, y pairs), from the table 8C0F3714 */
    HitBox outline;                 /* +0x354: the outline's box (box_init; area_rotate by the owner's turn) */
} Chain;

void chain_make(RingOwner *owner);              /* 8C0B58DC */
void chain_update(void *work);                  /* 8C0B583C */

#endif
