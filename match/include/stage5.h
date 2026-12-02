/* stage5.h: stage 5's phases (match/src/stage5.c): its banks, its start-up light and fog, its wipe, objects, music, the fog
   and light faded to new ones. */
#ifndef STAGE5_H
#define STAGE5_H

#include "sdk.h"

void stage5_load_obj00(Sint32 async);   /* 8C0C1FE0 */
void stage5_load_obj01(Sint32 async);   /* 8C0C1FF8 */
void stage5_load_obj02(Sint32 async);   /* 8C0C2010 */
void stage5_load_obj03(Sint32 async);   /* 8C0C2028 */
void stage5_load_bg00(Sint32 async);    /* 8C0C2040 */
void stage5_load_bg01(Sint32 async);    /* 8C0C2058 */
void stage5_load_bg02(Sint32 async);    /* 8C0C2070 */
void stage5_load_banks_a(void);         /* 8C0C2088 */
void stage5_free_banks_a(void);         /* 8C0C20B8 */
void stage5_load_banks_b(void);         /* 8C0C20D0 */
void stage5_free_banks_b(void);         /* 8C0C2100 */
void stage5_load_banks_c(void);         /* 8C0C2118 */
void stage5_init(void);                 /* 8C0C2134 */
void stage5_wipe(void);                 /* 8C0C2268 */
void stage5_objs(void);                 /* 8C0C2278 */
void stage5_music(void);                /* 8C0C2304 */
void stage5_fog_a(void);                /* 8C0C232C (its body 8C0C2330 is in it) */
void stage5_light_fade(void);           /* 8C0C2390 */

#endif
