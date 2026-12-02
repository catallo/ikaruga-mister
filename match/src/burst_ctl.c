/* burst_ctl.c: the ring bursts. A controller task (list 3, work 0x48) fires five bursts, 75 frames apart, each a ring
   of twelve spokes: its spoke template (at its +8) is copied, turned by a random angle, and each spoke's shot
   (8C0A8A20, another file) is made with the template's two angle bytes set. The controller waits while watch
   slot 0 has works in it, and ends after five bursts or 900 frames. */
#include "sdk.h"
#include "task.h"
#include "watch.h"
#include "burst_ctl.h"

extern Uint32 rand16(void);                     /* 8C079530 */
extern void FUN_8c0a8a20(Uint32 *spoke);        /* 8C0A8A20: a spoke's shot (another file; not named yet) */

/* 8C0A8D98: a burst: the template (16 words) is copied, and its angle bytes (word 14: bytes 1 and 2) are set for
   each of the twelve spokes, from a random start turning by 0x1555 a spoke, and each spoke's shot is made from it */
Sint32 burst_ring_spawn(Uint32 *tmpl)
{
    Uint32 spoke[16];
    Uint8 *b = (Uint8 *)spoke;
    Sint32 angle;
    Sint32 hi;
    Sint32 k;
    Sint32 i;

    for (i = 0; i < 16; i++) {
        spoke[i] = tmpl[i];
    }
    angle = rand16();
    hi = angle >> 8;
    for (k = 0; k < 12; k++) {
        b[0x39] = hi;
        b[0x3A] = angle;
        FUN_8c0a8a20(spoke);
        hi = hi + 0x15;
        angle = angle + 0x1555;
    }
    return 0;
}

/* 8C0A8E3C: the controller's update. While its frame count is under 901 and it has fired fewer than five bursts:
   state 0 waits until watch slot 0 is empty, state 1 counts 75 frames, state 2 sets the template for the burst
   (even bursts with one kind of spoke, odd with another) and fires it. Otherwise it ends */
void burst_ctl_update(void *work)
{
    BurstCtl *c = work;

    if (c->frame < 0x385 && c->count < 5) {
        if (c->state == 0) {
            if (watch_count(0) == 0) {
                c->state = c->state + 1;
            }
        } else if (c->state == 1) {
            c->timer = c->timer + 1;
            if (c->timer == 0x4B) {
                c->timer = 0;
                c->state = c->state + 1;
            }
        } else if (c->state == 2) {
            if ((c->count & 1) == 0) {
                c->tmpl[0x10] = 0;
                c->tmpl[0x11] = 0x80;
                c->tmpl[0x12] = 0;
                c->tmpl[0x13] = 0;
                c->tmpl[0x38] = 0;
                c->tmpl[0x3B] = 0xFF;
                c->tmpl[0x3C] = 0;
            } else {
                c->tmpl[0x10] = 0;
                c->tmpl[0x11] = 0;
                c->tmpl[0x12] = 0;
                c->tmpl[0x13] = 0;
                c->tmpl[0x38] = 1;
                c->tmpl[0x3B] = 1;
                c->tmpl[0x3C] = 0;
            }
            burst_ring_spawn((Uint32 *)c->tmpl);
            c->count = c->count + 1;
            c->state = 1;
        }
        c->frame = c->frame + 1;
    } else {
        task_end(c);
    }
}

/* 8C0A8F0C: makes a burst controller (task_create, update 8C0A8E3C, work 0x48, list 3) with its state, frame,
   count and timer 0 and the spoke template copied from tmpl (16 words). Returns 0 */
Sint32 burst_ctl_make(Uint32 *tmpl)
{
    BurstCtl *c = task_create(burst_ctl_update, 0, 0x48, 3);
    Sint32 i;

    if (c != 0) {
        c->state = 0;
        c->timer = 0;
        c->count = 0;
        c->frame = 0;
        for (i = 0; i < 16; i++) {
            ((Uint32 *)c->tmpl)[i] = tmpl[i];
        }
    }
    return 0;
}
