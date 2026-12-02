/* scene_env.h: a scene's start light and fog (scene_env_init), and its background task (match/src/scene_env.c): a model
   drawn at the middle with its motion, its strips scrolled. The task is on list 0, work 0xC, made by scene_env_make. */
#ifndef SCENE_ENV_H
#define SCENE_ENV_H

#include "sdk.h"
#include "model.h"

typedef struct SceneEnv {
    Uint32 unk_00;                  /* +0x00: 0 at make */
    Float frame;                    /* +0x04: the model's motion frame (0 at make; stepped by 0.28 a frame) */
    CnkStrips *strips;              /* +0x08: the model's first strip chunk with UVs (cnk_strips_open), scrolled by -1 a frame */
} SceneEnv;

void scene_env_init(void);                  /* 8C0D0718: the light and the fog at a scene's start */
void scene_env_make(void);                  /* 8C0D081C: the init, then the background task (end 8C0D0810) */
void scene_env_draw(void *work);            /* 8C0D065C: the model with its motion, under the camera */
void scene_env_update(void *work);          /* 8C0D06D8: the strips scroll and the motion steps */
void scene_env_end(void *work);             /* 8C0D0810: the strips are closed */

#endif
