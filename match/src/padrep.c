/* padrep.c: the pads' buttons repeated while held (the menus): a button fires on the frame it goes down, then
   from the 15th frame held every other frame */
#include "sdk.h"
#include "main.h"
#include "game.h"
#include "padrep.h"

Uint32 pad_repeat_bits[PAD_REPEAT_BUTTONS] = {
    PAD_UP, PAD_DOWN, PAD_LEFT, PAD_RIGHT, PAD_START, PAD_B1, PAD_B2, PAD_B3, 0x400, 0x200, 0x100,
};

/* 8C07FD70: a player's repeated buttons, into pad_repeat[player] */
void pad_repeat_update(Sint32 player)
{
    Uint32 on, out, i;

    out = 0;
    on = (Uint16)pad1_q[player]->on;
    for (i = 0; i < PAD_REPEAT_BUTTONS; i++) {
        if (on & pad_repeat_bits[i]) {
            if (pad_repeat_count[player][i] == 0) {
                out |= pad_repeat_bits[i];
                pad_repeat_count[player][i]++;
            } else if (pad_repeat_count[player][i] == 15) {
                out |= pad_repeat_bits[i];
                pad_repeat_count[player][i]--;
            } else {
                pad_repeat_count[player][i]++;
            }
        } else {
            pad_repeat_count[player][i] = 0;
        }
    }
    pad_repeat[player] = out & 0xFFFF;
}

/* 8C07FE10: both players' */
void pad_repeat_frame(void)
{
    pad_repeat_update(0);
    pad_repeat_update(1);
}

/* 8C07FE28: every button let go */
void pad_repeat_init(Uint8 x)
{
    Uint32 i;

    pad_repeat_unk = x;
    i = 0;
    do {
        pad_repeat_count[0][i] = 0;
        pad_repeat_count[1][i] = 0;
    } while (++i < PAD_REPEAT_BUTTONS);
}
