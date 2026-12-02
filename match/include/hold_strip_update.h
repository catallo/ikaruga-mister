/* hold_strip_update.h: the update of the strip task (hold_strip_make, hold_strip.c; its draw is strip_3d_draw, strip_3d.c):
   a ribbon that flies toward the last boss's core (the place DAT_8c200e18 points at) and trails 16 quads behind it. */
#ifndef HOLD_STRIP_UPDATE_H
#define HOLD_STRIP_UPDATE_H

#include "sdk.h"

typedef struct StripVtx {           /* a corner of the ribbon (the layout of NJS_TEXTURE_VTX, 0x18 bytes) */
    Float x, y, z;                  /* +0x00: in the view */
    Float u, v;                     /* +0x0C: u 0 on one side, 0.5 on the other; v along the ribbon */
    Uint32 col;                     /* +0x14: its alpha in the top byte, 0xFFFFFF */
} StripVtx;

typedef struct HoldStripWork {      /* 0x3C4 bytes, task list 2 */
    Uint8 colour;                   /* +0x00: the colour (0 or not; hold_strip_make adds 8 to the flags) */
    Uint8 dir;                      /* +0x01: which way it turns: 0 not yet, 1 up, 2 down */
    Uint8 state;                    /* +0x02: 0 flying to the target, 1 arrived (ends the trail), 2 the trail fades */
    Uint8 head;                     /* +0x03: the place of the newest point in the history (0 to 15) */
    Sint8 count;                    /* +0x04: the points of the trail (up to 16); counts down once it is over */
    Uint8 alpha;                    /* +0x05: the trail's alpha (0xFF; down by 16 a frame in state 2) */
    Uint8 wait;                     /* +0x06: frames before it aims at the target again (0x10 when made) */
    Uint8 flags;                    /* +0x07: bit 0 the pieces it sheds when it arrives, bit 1 */
    Sint32 rate;                    /* +0x08: its turn a frame (0x100 up to 0x400) */
    Sint32 angle;                   /* +0x0C: its heading */
    Sint32 aim;                     /* +0x10: the angle to the target (as it was when it aimed last) */
    Float speed;                    /* +0x14: its speed (0.25 to 5) */
    Float x, y, z;                  /* +0x18: its place */
    Float vel[3];                   /* +0x24: its move this frame */
    Float hist[16][2];              /* +0x30: its last 16 places (x, y) */
    StripVtx verts[32];             /* +0xB0: the ribbon, two corners a point */
    Float v0;                       /* +0x3B0: v of the first point */
    Float dv;                       /* +0x3B4: v along the ribbon, each point */
    Float view[3];                  /* +0x3B8: its place in the view */
} HoldStripWork;

void hold_strip_update(HoldStripWork *w);       /* 8C0CE8F0 */

#endif
