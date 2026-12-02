/* padrep.h: the pads' buttons repeated while held (match/src/padrep.c), for the menus */
#ifndef PADREP_H
#define PADREP_H

#include "sdk.h"

#define PAD_REPEAT_BUTTONS 11

extern Uint32 pad_repeat_bits[PAD_REPEAT_BUTTONS];     /* the buttons, as Pad.on has them */
extern Uint8 pad_repeat_unk;                            /* set by pad_repeat_init; not read here */
extern Uint8 pad_repeat_count[2][PAD_REPEAT_BUTTONS];   /* each player's frames each button has been held */
extern Uint32 pad_repeat[2];                            /* each player's buttons that fire this frame */

void pad_repeat_update(Sint32 player);
void pad_repeat_frame(void);
void pad_repeat_init(Uint8 x);

#endif
