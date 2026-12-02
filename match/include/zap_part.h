/* zap_part.h: parts made from a stage's spec (match/src/zap_part.c): a family B part with its fade (zap_fade_make), one
   that sways across (zap_sway_make, its step zap_sway_step), and a part with its own update and draw (zap_part_make).
   The sway's room (the part's extra) is a SwayFx. */
#ifndef ZAP_PART_H
#define ZAP_PART_H

#include "sdk.h"
#include "part.h"

typedef struct SwayFx {
    Uint16 count;                   /* +0x00: the frames to wait before the sway (spec +0x39, +0x3A); it counts down */
    Uint16 unk_02;
    Float amp;                      /* +0x04: the sway's width (spec +0x18) */
    Float base;                     /* +0x08: the sway's centre (spec +0x1C) */
    Sint32 speed;                   /* +0x0C: the angle's step, up by 0x20 a frame to 0x200 */
    Sint32 angle;                   /* +0x10: the sway's angle, up by the step a frame to 0x8000 */
} SwayFx;

void zap_part_make(Sint32 *src);                /* 8C0B0530 */
void zap_fade_make(Sint32 *src);                /* 8C0B0670 */
Sint32 zap_sway_step(void *work);               /* 8C0B06C8 */
void zap_sway_make(Sint32 *src);                /* 8C0B0780 */

#endif
