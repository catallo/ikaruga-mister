/* stage4_pod.h: stage 4's swinging pods (match/src/stage4_pod.c): the second kind of piece on a part's two sides, each a
   task on list 3 with an 0x84-byte work (its header before it). Its start values are set by stage4_pod_init (the
   node tree's start hook); stage4_pod_update swings it to and fro, fires its wisps and ends it when its hit points
   are out; stage4_pod_draw draws it in the part's matrix. */
#ifndef STAGE4_POD_H
#define STAGE4_POD_H

#include "sdk.h"
#include "collide.h"
#include "model.h"
#include "stage4_set.h"

/* a pod (the work of stage4_pod_update, 0x84 bytes) */
typedef struct Stage4Pod {
    Uint8 drawn;                    /* +0x00: the model draw's result (obj_model_draw_nodes) */
    Uint8 unk_01[3];
    NJS_POINT3 pos;                 /* +0x04: its place (x and y from point_to_field, z zero) */
    NJS_POINT3 vel;                 /* +0x10: its velocity (zero at make) */
    Sint32 unk_1c;
    Sint32 angle;                   /* +0x20: its swing angle (0x8000 at make) */
    Sint32 unk_24;
    HitObj hit;                     /* +0x28: its hit object (obj_make); its hit points are at +0x30 */
    Stage4Part *part;               /* +0x68: the part it hangs from */
    ModelNode *nodes;               /* +0x6C: its node tree (model_nodes_open 0x20006) */
    Uint8 index;                    /* +0x70: 0 or 1: which pod of the part (its matrix) */
    Uint8 unk_71;
    Uint8 flip;                     /* +0x72: the swing's direction: 1 while it swings up, 0 down */
    Uint8 unk_73;
    Sint16 timer;                   /* +0x74: frames to its next shot */
    Uint8 unk_76[2];
    NJS_POINT3 aim;                 /* +0x78: the place its shots start from (its point_to_field place, z zero) */
} Stage4Pod;

void stage4_pod_init(void *work);                   /* 8C0BC754: the pod's start values (the node tree's hook) */
void stage4_pod_draw(void *work);                   /* 8C0BC7C8: the pod's draw */
void stage4_pod_update(void *work);                 /* 8C0BC890: the pod's update */

#endif
