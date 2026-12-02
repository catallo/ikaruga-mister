/* quad_arm.h: a four-armed object (match/src/quad_arm.c): its work's draw fields */
#ifndef QUAD_ARM_H
#define QUAD_ARM_H

#include "sdk.h"
#include "model.h"

/* the work of a four-armed object (0xA8 bytes, its task header before it) */
typedef struct QuadArm {
    NJS_POINT3 pos;                 /* +0x00: its place (njTranslateEx) */
    Uint8 pad_0c[0x0C];
    Sint32 angle_x;                 /* +0x18: its turn about X (njRotateX in its draw) */
    Uint8 pad_1c[0x08];
    Float matrix_arms[16];          /* +0x24: the matrix the four arms are drawn in (njSetMatrix) */
    Float matrix_model[16];         /* +0x64: the matrix of the 0x30006 model (njSetMatrix) */
    ModelNode *nodes;               /* +0xA4: its model 0x30000's nodes (model_nodes_open) */
} QuadArm;

void quad_arm_draw(QuadArm *w);     /* 8C0C8270 */

#endif
