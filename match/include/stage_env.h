/* stage_env.h: a stage's light and fog (match/src/stage_env.c): the light's angles and colours, and the fog's range
   and colour, set when a stage begins. */
#ifndef STAGE_ENV_H
#define STAGE_ENV_H

#include "sdk.h"

void stage_env_1(void);                 /* 8C094754: stage 1's light and fog */
void stage_light_warm(void);            /* 8C094878: the light's colour turned warm */
void stage_env_2(void);                 /* 8C0948A8: the second stage's light and fog */

#endif
