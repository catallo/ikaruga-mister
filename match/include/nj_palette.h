/* nj_palette.h: the palette file's chunk (a PVP's PVPL chunk, as njLoadPaletteData reads it) for match/src/nj_palette.c
   (tests in match/tests/nj_palette.py). The routine's prototype and NJS_TEXPALETTE come from the SDK's headers (sdk.h). */
#ifndef NJ_PALETTE_H
#define NJ_PALETTE_H

#include "nj_texman.h"

/* a PVPL chunk: 'PVPL', its size (the data is size - 8 bytes, from +16), then the 8 bytes of header: the colour mode
   (its low byte is read; the high byte is not), the bank, the entry offset and the entry count, and the colours */
typedef struct {
    Sint32 chunk;               /* +0: 'PVPL' (0x4C505650) */
    Sint32 size;                /* +4 */
    Uint8 mode;                 /* +8: the colour mode (the low byte of a 16-bit field) */
    Uint8 mode_hi;              /* +9 */
    Sint16 bank;                /* +10: the palette bank (njSetPaletteBank) */
    Sint16 offset;              /* +12: the entry offset */
    Sint16 count;               /* +14: the entry count */
} NJS_PVPL_HEAD;                /* 16 bytes; the colours follow it */

/* the routine of nj_palette.c, in address order */
void njSetPaletteBank(Uint32 bank);

#endif
