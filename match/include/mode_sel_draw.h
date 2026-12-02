/* mode_sel_draw.h: the mode select's draw (match/src/mode_sel_draw.c): its work (the task mode05_modesel makes, 0x24 bytes:
   mode_sel.h's ModeSelWork, here with the fields the draw reads named) and the table of places it draws at. */
#ifndef MODE_SEL_DRAW_H
#define MODE_SEL_DRAW_H

#include "sdk.h"

typedef struct ModeSelDrawWork {
    Float x;                    /* +0x00: the options' x (770 when made) */
    Uint32 unk_04;              /* +0x04 */
    Uint32 unk_08;              /* +0x08 */
    Uint32 frames;              /* +0x0C: the frames counted; the number drawn is this over 60 */
    Uint16 state;               /* +0x10: the scene's state (the number shows in 2, 3, 7 and 8) */
    Uint16 unk_12;              /* +0x12 */
    Uint16 timer;               /* +0x14 */
    Sint16 cursor;              /* +0x16: the option chosen */
    Uint8 fade;                 /* +0x18: the whole screen's alpha */
    Uint8 lit[3];               /* +0x19: each option's alpha (lit) */
    Uint8 arrow;                /* +0x1C: the arrow's alpha */
    Uint8 unk_1D[5];            /* +0x1D */
    Uint8 three;                /* +0x22: 1 for the three-option layout (the backup's byte is 3) */
    Uint8 unk_23;               /* +0x23 */
} ModeSelDrawWork;

/* 8C114CA8: places (x, y, z) 12 bytes each: 0 and 1 where the number goes, 2 to 5 the two options' places, 6 to 11 the
   three options', 12 to 15 the two groups of three sprites, 16 and 17 the title's */
extern Float mode_sel_pos[18][3];

void mode_sel_draw(ModeSelDrawWork *w);         /* 8C0D0914 */

#endif
