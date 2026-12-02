/* shot_model.h: the shots that carry a model (match/src/shot_model.c): a work of 0x184 bytes and the caller's extra
   bytes after it, with its model's nodes (+0x178) and its extra block (+0x184, pointed to by +0x180) */
#ifndef SHOT_MODEL_H
#define SHOT_MODEL_H

#include "sdk.h"

Uint8 *shot_model_make(Uint8 *spec, Uint32 extra);
void shot_model_end(void *work);
void shot_node_draw(void *work);                 /* 8C0A9510: a one-node shot's node draw */

#endif
