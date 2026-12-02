/* burst_ctl.h: the ring burst controller (match/src/burst_ctl.c): a task on list 3 that makes five bursts of a ring
   of twelve spokes, each burst 75 frames after the last, once the watch slot 0 has no works in it. */
#ifndef BURST_CTL_H
#define BURST_CTL_H

#include "sdk.h"

/* the controller's work (0x48 bytes); its spoke template at +8 is the 0x40 bytes burst_ring_spawn reads */
typedef struct BurstCtl {
    Uint8 state;                    /* +0x00: 0 waits for watch slot 0 to be empty, 1 counts 75 frames, 2 fires a burst */
    Uint8 count;                    /* +0x01: bursts fired so far (the controller ends at 5) */
    Uint16 frame;                   /* +0x02: frames run (the controller ends past 900) */
    Uint16 timer;                   /* +0x04: frames in state 1 */
    Uint8 unk_06[2];
    Uint8 tmpl[0x40];               /* +0x08: the spoke template; its bytes 0x10..0x13, 0x38, 0x3B and 0x3C are set by each burst */
} BurstCtl;

Sint32 burst_ring_spawn(Uint32 *tmpl);
void burst_ctl_update(void *work);
Sint32 burst_ctl_make(Uint32 *tmpl);

#endif
