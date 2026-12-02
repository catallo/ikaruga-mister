/* stage3.h: stage 3's phases (match/src/stage3.c): its fog and light faded to new ones, its music and wipe, and the
   stage's start (mode 8). */
#ifndef STAGE3_H
#define STAGE3_H

#include "sdk.h"

void stage3_fog_a(void);                /* 8C0AC454 */
void stage3_light_a(void);              /* 8C0AC4B8 */
void stage3_fog_b(void);                /* 8C0AC54C */
void stage3_light_b(void);              /* 8C0AC5B0 */
void stage3_music(void);                /* 8C0AC648 */
void stage3_music_quiet(void);          /* 8C0AC670 */
void stage3_wipe(void);                 /* 8C0AC684 */
void stage3_music_boss(void);           /* 8C0AC694 */
Sint32 stage3_start(void);                /* 8C0AC6A0 */

#endif
