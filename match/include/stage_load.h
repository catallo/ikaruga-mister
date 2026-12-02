/* stage_load.h: stage 1's banks (match/src/stage_load.c): loaded by name and bank, freed, the stage's lists cleared
   when it ends, and its opening wipe. */
#ifndef STAGE_LOAD_H
#define STAGE_LOAD_H

#include "sdk.h"

void stage_load_bg00(Sint32 async);     /* 8C0949AC */
void stage_load_bg01(Sint32 async);     /* 8C0949C4 */
void stage_load_obj00(Sint32 async);    /* 8C0949DC */
void stage_load_obj01(Sint32 async);    /* 8C0949F4 */
void stage_load_bg02(Sint32 async);     /* 8C094A0C */
void stage_load_bg02b(Sint32 async);    /* 8C094A24 */
void stage_load_bg03(Sint32 async);     /* 8C094A3C */
void stage_load_boss(Sint32 async);     /* 8C094A54 */
void stage_load_all(void);              /* 8C094A6C */
void stage_load_free(void);             /* 8C094A94 */
void stage_clear_lists(void);           /* 8C094498 */
void stage_wipe(void);                  /* 8C09499C */

#endif
