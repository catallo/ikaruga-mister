/* chain.c: the chain of the ring (chain.h): its make and its update */
#include "sdk.h"
#include "task.h"
#include "collide.h"
#include "area.h"
#include "hub.h"
#include "chain.h"

/* 8C0B583C: the chain's update (task chain_update, list 1). Ends when the owner is dying or its on flag is clear.
   Else each segment's box is added at the owner's place; the outline is turned by the owner's turn and added too */
void chain_update(void *work)
{
    Chain *c = work;
    RingOwner *owner = c->owner;
    Sint32 i;

    if (((Task *)owner - 1)->dying != 0) {
        task_end(c);
        return;
    }
    if (owner->on == 0) {
        task_end(c);
        return;
    }
    for (i = 0; i < 14; i++) {
        area_add((Float *)&owner->pos, (Area *)&c->seg_box[i]);
    }
    area_rotate((Area *)&c->outline, (Float *)0x8C0F3714, owner->turn);
    area_add((Float *)&owner->pos, (Area *)&c->outline);
}

/* 8C0B58DC: makes the chain on the owner (task chain_update, list 1, work 0x36C). Each segment takes the table
   8C0F3754's eight words as its points and a box of them (four points); each box is turned by i times 0x1249; the
   outline takes the table 8C0F3714's words and its box (eight points) */
void chain_make(RingOwner *owner)
{
    Chain *c = task_create(chain_update, 0, 0x36C, 1);
    Sint32 i;

    if (c != 0) {
        c->owner = owner;
        for (i = 0; i < 14; i++) {
            Uint32 *src = (Uint32 *)0x8C0F3754;
            Uint32 *dst = (Uint32 *)c->seg_pts[i];
            Sint32 j;

            for (j = 0; j < 8; j++) {
                dst[j] = src[j];
            }
            box_init(&c->seg_box[i], c->seg_pts[i], 4);
        }
        for (i = 0; i < 14; i++) {
            area_rotate((Area *)&c->seg_box[i], (Float *)0x8C0F3754, i * 0x1249);
        }
        for (i = 0; i < 16; i++) {
            ((Uint32 *)c->outline_pts)[i] = ((Uint32 *)0x8C0F3714)[i];
        }
        box_init(&c->outline, c->outline_pts, 8);
    }
}
