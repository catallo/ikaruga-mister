/* stage2.h: stage 2's phases (match/src/stage2.c): the banks its script loads and frees at each point, its light
   and fog (set at the start, then faded to new ones), its music and the stage's start (mode 7). */
#ifndef STAGE2_H
#define STAGE2_H

#include "sdk.h"

void stage2_load_obj00(Sint32 async);   /* 8C0A1208 */
void stage2_load_obj01(Sint32 async);   /* 8C0A1220 */
void stage2_load_bg00(Sint32 async);    /* 8C0A1238 */
void stage2_load_bg00b(Sint32 async);   /* 8C0A1250 */
void stage2_load_bg01(Sint32 async);    /* 8C0A1268 */
void stage2_load_boss(Sint32 async);    /* 8C0A1280 */
void stage2_load_first(void);           /* 8C0A1298 */
void stage2_free_bg00(void);            /* 8C0A12D4 */
void stage2_load_bg00b_now(void);       /* 8C0A12E0 */
void stage2_free_bg00b(void);           /* 8C0A12EC */
void stage2_load_late(void);            /* 8C0A12F8 */
void stage2_free_obj(void);             /* 8C0A1320 */
void stage2_load_boss_bank(void);       /* 8C0A1338 */
void stage2_env_start(void);            /* 8C0A1354 */
void stage2_fog_dusk(void);             /* 8C0A149C */
void stage2_fog_dusk_far(void);         /* 8C0A1500 */
void stage2_light_dusk(void);           /* 8C0A155C */
void stage2_fog_night(void);            /* 8C0A15FC */
void stage2_env_night(void);            /* 8C0A1660 */
void stage2_music(void);                /* 8C0A17C0 */
void stage2_music_quiet(void);          /* 8C0A17F4 */
void stage2_music_boss(void);           /* 8C0A1808 */
void stage2_wipe(void);                 /* 8C0A1814 */
Sint32 stage2_start(void);              /* 8C0A1824 */
void stage2_hud_pair_a(Uint8 *base, Uint8 i);  /* 8C0A1900 */
void stage2_hud_pair_b(Uint8 *base, Uint8 i);  /* 8C0A1BD4 */
void stage2_part_a0_hit(Uint8 *obj);    /* 8C0A19A8 */
void stage2_part_a0_draw(Uint8 *obj);   /* 8C0A19F4 */
void stage2_part_a1_hit(Uint8 *obj);    /* 8C0A1AA8 */
void stage2_part_a1_draw(Uint8 *obj);   /* 8C0A1B20 */
void stage2_part_b0_hit(Uint8 *obj);    /* 8C0A1C74 */
void stage2_part_b0_draw(Uint8 *obj);   /* 8C0A1CC0 */
void stage2_part_b1_hit(Uint8 *obj);    /* 8C0A1D70 */
void stage2_part_b1_draw(Uint8 *obj);   /* 8C0A1DE8 */
void stage2_wings_start(void);          /* 8C0A10D0 */

#endif
