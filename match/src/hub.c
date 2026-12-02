/* hub.c: a hub of the ring (hub.h): its make. The hub's update and draw are in the ring's other part (8C0B53C4,
   8C0B533C), and it makes its petals (petal.c). */
#include "sdk.h"
#include "task.h"
#include "hub.h"

extern void FUN_8c0b53c4(void *work);          /* 8C0B53C4: the hub's update (its other file) */
extern void FUN_8c0b533c(void *work);          /* 8C0B533C: the hub's draw (its other file) */

/* 8C0B54B4: makes a hub (task FUN_8c0b53c4, draw FUN_8c0b533c, list 3, work 0x60) on the owner with its spin and
   its side flag: its angle is the owner's base angle (+0x20) plus the spin; its petals are none yet */
void hub_make(RingOwner *owner, Sint32 spin, Uint8 flag)
{
    Hub *h = task_create(FUN_8c0b53c4, FUN_8c0b533c, 0x60, 3);

    if (h != 0) {
        h->owner = owner;
        h->spin = spin;
        h->angle = owner->base + spin;
        h->state = 0;
        h->flag = flag;
        h->petal[3] = 0;
        h->petal[2] = 0;
        h->petal[1] = 0;
        h->petal[0] = 0;
    }
}
