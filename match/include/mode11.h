/* mode11.h: mode 11 (match/src/mode11.c): its start and the stage's end calls. */
#ifndef MODE11_H
#define MODE11_H

#include "sdk.h"

Sint32 mode11_handler(void);                            /* 8C0D4480: mode 11 starts */
void stage_fade_out(void);                              /* 8C0D4120: the stage's end fade to black over 90 frames */
void stage_snd_stop(void);                              /* 8C0D4450: the stage's end: the sounds stop */

#endif
