/* rank_scene.h: the ranking scene's set-up and its view (match/src/rank_scene.c): the bank RANKING loaded by name, the
   scene's light and fog (rank_env_init), and the view's task: a model under the camera at its motion's frame. */
#ifndef RANK_SCENE_H
#define RANK_SCENE_H

#include "sdk.h"

Sint32 rank_bank_load(Uint8 async);                     /* 8C0D3CDC: the bank RANKING (2) by name */
void rank_env_init(void);                               /* 8C0D3F48: the scene's light, and its fog */
void rank_view_draw(void *work);                        /* 8C0D3ED8: the view's model under the camera at its frame */
void rank_view_update(void *work);                      /* 8C0D3F30: the view's motion steps by a frame */
void rank_view_make(void);                              /* 8C0D4078: the scene's env and the view's task */

#endif
