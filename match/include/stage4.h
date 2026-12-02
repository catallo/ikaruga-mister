/* stage4.h: stage 4's phases (match/src/stage4.c): its banks, its start-up light and fog, the fog and light faded
   to new ones, its music, its shot sound and wipe, and the stage's start (mode 9). */
#ifndef STAGE4_H
#define STAGE4_H

#include "sdk.h"

void stage4_load_bg00(Sint32 async);    /* 8C0B7AB4 */
void stage4_load_obj00(Sint32 async);   /* 8C0B7ACC */
void stage4_load_obj01(Sint32 async);   /* 8C0B7AE4 */
void stage4_load_all(void);             /* 8C0B7AFC */
void stage4_init(void);                 /* 8C0B7B24 */
void stage4_fog_a(void);                /* 8C0B7C68 */
void stage4_fog_b(void);                /* 8C0B7CC4 */
void stage4_fog_c(void);                /* 8C0B7DB8 */
void stage4_fog_d(void);                /* 8C0B7EA8 */
void stage4_fog_e(void);                /* 8C0B7F08 */
void stage4_fog_f(void);                /* 8C0B7F6C */
void stage4_music(void);                /* 8C0B7FCC */
void stage4_wipe(void);                 /* 8C0B7FF4 */
void stage4_music_101(void);            /* 8C0B8004 */
void stage4_music_102(void);            /* 8C0B8018 */
void stage4_music_100(void);            /* 8C0B802C */
void stage4_shot_101(void);             /* 8C0B803C */
void stage4_music_103(void);            /* 8C0B8050 */
void stage4_music_boss(void);           /* 8C0B8064 */
void stage4_music_quiet(void);          /* 8C0B8070 */
Sint32 stage4_start(void);                /* 8C0B8084 */

#endif
