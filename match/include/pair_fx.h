/* pair_fx.h: the pair of big objects (match/src/pair_fx.c): a controller task (list 3, a byte of work) made with
   two objects from FUN_8c09744c, which lose it when the stage passes 2100; and the two models those objects draw. */
#ifndef PAIR_FX_H
#define PAIR_FX_H

#include "sdk.h"
#include "model.h"

/* a big object (made by FUN_8c09744c; its update is 8C0971D4, not here): its model is drawn by its nodes, its beam
   (a sprite per each of its four places) is drawn while its length is over 0 */
typedef struct PairObj {
    Uint8 done;                     /* +0x00: the model's result: 0 shows the flash (node_flash) and hits (hit_list_add) */
    Uint8 unk_01[3];
    NJS_POINT3 pos;                 /* +0x04: its place (x, y, and z before the camera's distance) */
    Uint8 unk_10[0x10];
    Sint32 rot_y;                   /* +0x20: turned about Y */
    Sint32 rot_z;                   /* +0x24: and about Z */
    Uint8 unk_28[2];                /* +0x28: the DrawObj (obj_model_draw_nodes_motion) starts here */
    Uint8 kind;                     /* +0x2A: its kind (bit 0 picks the colour bit of its flags) */
    Uint8 unk_2b[0xC4 - 0x2B];
    Float frame;                    /* +0xC4: the model's motion frame */
    NJS_POINT3 arm[4];              /* +0xC8: four places the beam's sprites are drawn at */
    Uint8 unk_f8[0x1B0 - 0xF8];
    Float length;                   /* +0x1B0: the beam's length (its sprites' scale); the beam draws while over 0 */
    Sint32 angle;                   /* +0x1B4: the first beam sprite's angle (0x4000 apart) */
    Uint8 unk_1b8[0x1C4 - 0x1B8];
    ModelNode *nodes;               /* +0x1C4: the model's nodes */
} PairObj;

void pair_update(void *work);
void pair_draw(void *work);
void pair_create(void);
Sint32 pair_model_a(void *obj);
Sint32 pair_model_b(void *obj);

#endif
