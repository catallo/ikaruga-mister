/* rank_logo.h: the ranking's logo (match/src/rank_logo.c): a model under the camera that turns at its motion's frame,
   its light, and its task (rank_logo_make). */
#ifndef RANK_LOGO_H
#define RANK_LOGO_H

#include "sdk.h"

void rank_light_init(void);                             /* 8C0D1EBC: the ranking's light */
void rank_logo_update(void *work);                        /* 8C0D1E4C: the logo's angle and motion frame each frame */
void rank_logo_draw(void *work);                          /* 8C0D1DBC: the logo's model at its frame */
void rank_logo_make(void);                              /* 8C0D1F20: the light and the logo's task */

#endif
