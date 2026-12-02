/* hub.h: the hubs of the ring (match/src/hub.c): a hub is a task (FUN_8c0b53c4 update, FUN_8c0b533c draw, work 0x60,
   list 3) on the ring's owner, which makes its petals (petal.h) and turns round the owner. The owner (RingOwner) is
   the ring's task work (8C0B42A8's); its fields here are the ones the hubs, petals and the ring's chain read. */
#ifndef HUB_H
#define HUB_H

#include "sdk.h"

/* the ring's owner: the fields the hubs, petals and the ring's chain read (partly; the rest is the owner's own) */
typedef struct RingOwner {
    Uint8 pad_00[5];
    Uint8 reach;                    /* +0x05: the owner's level; the petals' speed and their state 1 go by it */
    Uint8 pad_06[0x0E];
    Uint8 on;                       /* +0x14: nonzero while the petals and the chain are in play */
    Uint8 pad_15[0x07];
    Sint32 turn;                    /* +0x1C: the chain's turn angle (area_rotate of the chain's outline) */
    Sint32 base;                    /* +0x20: the angle a hub's own spin is added to */
    Uint8 pad_24[0x10];
    Uint8 done;                     /* +0x34: nonzero when the owner is going: the petals burst and end */
    Uint8 pad_35[0x1F];
    NJS_POINT3 pos;                 /* +0x54: the owner's place: the petals' and the chain's are placed from it */
} RingOwner;

/* a hub's work: 0x60 bytes, with its task header before it */
typedef struct Hub {
    RingOwner *owner;               /* +0x00: the ring's owner */
    Uint8 state;                    /* +0x04: 0 at make; the hub's own counter (its petals are made when it is 1) */
    Uint8 flag;                     /* +0x05: the spec's flag (0 or 1): which side the petals take */
    Uint8 pad_06[2];
    Sint32 spin;                    /* +0x08: the hub's own angle (the spec's) */
    Sint32 angle;                   /* +0x0C: the hub's angle: the owner's base plus its spin */
    Float matrix[16];               /* +0x10: the hub's matrix (njGetMatrix in its draw, set for its petals) */
    void *petal[4];                 /* +0x50: its petals (petal_make), two on each side */
} Hub;

void hub_make(RingOwner *owner, Sint32 spin, Uint8 flag);      /* 8C0B54B4 */

#endif
