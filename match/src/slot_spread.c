/* slot_spread.c: an object's twelve slots, each set up by FUN_8c0c93e8 with its number, its mode (0x11 when the object's
   byte at +0x486 has bit 0 set, else 0x22) and its offset: the first six go down from 0xA400 by 0x880 each, the other six
   up from 0x5C00 by 0x880 each. */
#include "sdk.h"

void FUN_8c0c93e8(Uint8 *obj, Sint32 slot, Uint32 mode, Sint32 offset);     /* 8C0C93E8: sets a slot (not yet named) */

/* 8C0C5ACC: sets the object's twelve slots */
void slot_spread_set(Uint8 *obj)
{
    Sint32 i;
    Sint32 step = 0;

    for (i = 0; i < 12; i++) {
        Sint32 offset;
        Uint32 mode;

        if (i < 6) {
            offset = 0xA400 - step;
        } else {
            offset = (i - 6) * 0x880 + 0x5C00;
        }
        if ((obj[0x486] & 1) == 0) {
            mode = 0x22;
        } else {
            mode = 0x11;
        }
        FUN_8c0c93e8(obj, i, mode, offset);
        step = step + 0x880;
    }
}
