/* node_fx.h: the flash on a model's node (match/src/node_fx.c): two crossed sprites round a place (node_flash), and a
   task that keeps a model's nodes at a place with that flash (node_fx_create). */
#ifndef NODE_FX_H
#define NODE_FX_H

#include "sdk.h"
#include "model.h"

/* the task's work: 0x18 bytes, after the task header (node_fx_create) */
typedef struct NodeFx {
    Uint8 done;                     /* +0x00: 0 while it runs; the model's draw sets it (node_fx_draw) */
    Uint8 kind;                     /* +0x01: the flash's kind (bit 0: the smaller glow); the source's byte +0x38 */
    Uint8 unk_02[2];
    NJS_POINT3 pos;                 /* +0x04: its place */
    Float frame;                    /* +0x10: the model's motion frame (motion_step) */
    ModelNode *nodes;               /* +0x14: the model's nodes, opened for model 0x30002 */
} NodeFx;

void node_flash(Uint32 kind);
Sint32 node_model_draw(void *work);
void node_fx_draw(void *work);
void node_fx_update(void *work);
void node_fx_end(void *work);
NodeFx *node_fx_create(Float *src);

#endif
