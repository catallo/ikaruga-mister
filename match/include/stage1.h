/* stage1.h: stage 1's phases (match/src/stage1.c): the banks each phase of the stage loads and frees, its music,
   and the stage's start (mode 6). */
#ifndef STAGE1_H
#define STAGE1_H

#include "sdk.h"

void stage1_free_obj01(void);           /* 8C094AA0 */
void stage1_load_obj01_bg01(void);      /* 8C094AAC */
void stage1_load_obj00_bg02(void);      /* 8C094AC8 */
void stage1_free_bg01(void);            /* 8C094AF0 */
void stage1_load_bg03(void);            /* 8C094AFC */
void stage1_free_obj00_bg02(void);      /* 8C094B2C */
void stage1_load_boss(void);            /* 8C094B44 */
void stage1_music(void);                /* 8C094B6C */
Sint32 stage1_start(void);              /* 8C094B78 */

#endif
