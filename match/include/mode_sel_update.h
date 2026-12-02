/* mode_sel_update.h: the mode select's update (match/src/mode_sel_update.c): its work (the task mode05_modesel makes, 0x24 bytes:
   mode_sel.h's ModeSelWork and mode_sel_draw.h's ModeSelDrawWork, here with every field the update uses named). */
#ifndef MODE_SEL_UPDATE_H
#define MODE_SEL_UPDATE_H

#include "sdk.h"

typedef struct ModeSelUpdWork {
    Float x;                    /* +0x00: the options' x (770 when made, 770 down to the places they slide in from) */
    Float vel;                  /* +0x04: how far x moves a frame (slows by acc each frame) */
    Float acc;                  /* +0x08 */
    Uint32 frames;              /* +0x0C: frames left to choose in (0x4EB or 0x293 when made, 0x293 after the first choice) */
    Uint16 state;               /* +0x10: 0 fade in, 1 slide in (three-option layout), 2 and 3 choose (three options), 4 and 5
                                   the blink, 6 slide in (two options), 7 and 8 choose (two options), 9 leave */
    Uint16 count;               /* +0x12: frames in the state */
    Uint16 timer;               /* +0x14: 30 when the cursor moves (counts down); no choice while it runs */
    Sint16 cursor;              /* +0x16: the option chosen */
    Uint8 fade;                 /* +0x18: the whole screen's alpha */
    Uint8 lit[3];               /* +0x19: each option's alpha */
    Uint8 arrow;                /* +0x1C: the arrow's alpha */
    Uint8 mark[3];              /* +0x1D: each option's cursor mark alpha (0xFF when the cursor moved to it) */
    Uint16 blink;               /* +0x20: frames of the blink (30 down) */
    Uint8 three;                /* +0x22: 1 for the three-option layout */
    Uint8 unk_23;               /* +0x23 */
} ModeSelUpdWork;

void mode_sel_update(ModeSelUpdWork *w);        /* 8C0D0E88 */

#endif
