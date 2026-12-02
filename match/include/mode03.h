/* mode03.h: scene 3, a short scene (match/src/mode03.c): the task that fades it in, waits and fades out to the title. */
#ifndef MODE03_H
#define MODE03_H

#include "sdk.h"

typedef struct Mode03 {             /* the task's work (4 bytes, list 0; its header before it) */
    Uint16 timer;                   /* +0x00: frames in the state (up to 300 for the wait, to 90 for the fade out) */
    Uint8 state;                    /* +0x02: 0 waits for bank 2 and fades in, 1 holds, 2 fades out, 3 sets g_mode 2 */
    Uint8 loaded;                   /* +0x03: 1 once bank 2 is loaded (state 0) */
} Mode03;

Sint32 mode03_handler(void);        /* 8C0D0600: the scene's start: the task, bank 2 in the background, the screen dark */
void mode03_update(void *work);     /* 8C0D0548 */
void mode03_draw(void *work);       /* 8C0D0504 */

#endif
