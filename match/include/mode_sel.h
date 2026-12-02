/* mode_sel.h: the mode select (scene 5, match/src/mode_sel.c): its work (the task made by mode05_modesel) and its
   routines. */
#ifndef MODE_SEL_H
#define MODE_SEL_H

#include "sdk.h"

typedef struct ModeSelWork {    /* 0x24 bytes, the task made by mode05_modesel */
    Float unk_00;               /* +0x00: 770.0 when made */
    Uint32 unk_04;              /* +0x04 */
    Uint32 unk_08;              /* +0x08 */
    Uint32 unk_0C;              /* +0x0C: 0x4EB when the backup's byte 0x13 is 3, else 0x293 */
    Uint16 unk_10;              /* +0x10 */
    Uint16 unk_12;              /* +0x12 */
    Uint16 timer;               /* +0x14: 30 when the cursor moves (counts down) */
    Uint16 cursor;              /* +0x16: the option chosen, 0 to 2 */
    Uint8 unk_18;               /* +0x18 */
    Uint8 unk_19;               /* +0x19 */
    Uint8 unk_1A;               /* +0x1A */
    Uint8 unk_1B;               /* +0x1B */
    Uint8 unk_1C;               /* +0x1C */
    Uint8 arrow_back;           /* +0x1D: 0xFF when the cursor moved back (bit 0x10) */
    Uint8 arrow_fwd;            /* +0x1E: 0xFF when the cursor moved forward (bit 0x20) */
    Uint8 unk_1F[3];            /* +0x1F */
    Uint8 unk_22;               /* +0x22: 1 when the backup's byte is 3 */
    Uint8 unk_23;               /* +0x23 */
} ModeSelWork;

Sint32 mode05_modesel(void);                                /* 8C0D1580: scene 5 (mode 5) */
void mode_sel_pick(ModeSelWork *w);                         /* 8C0D0DD8 */
void mode_sel_cursor(ModeSelWork *w, Uint8 pad);            /* 8C0D0DFC */
void mode_sel_bank(Sint32 async);                           /* 8C0D1568 */

#endif
