/* stage4_pod_make.c: makes one of a stage 4 part's pods (stage4_part_init makes four, 8C0B8474): a task on list 3 with
   stage4_pod_update and stage4_pod_draw and an 0x84-byte work, its task header before it. Its hit object: team 0x35 for side
   0 and 0x36 for side 1, 60 hit points, power 1, the parts at 8C0F6A7C and 8C0F6A84. Its node tree (model 0x20006) has the
   start hook stage4_pod_init, and the task's end closes the tree (stage4_pod_end). Its swing's direction (+0x72) is set by its
   index: 1 and 3 swing up, 0 and 2 down; other indexes leave it. */
#include "sdk.h"
#include "task.h"
#include "collide.h"
#include "model.h"
#include "object.h"
#include "stage4_set.h"
#include "stage4_pod_make.h"

extern HitPart DAT_8c0f6a7c;               /* 8C0F6A7C: the pod's first parts */
extern HitPart DAT_8c0f6a84;               /* 8C0F6A84: the pod's second parts */
extern void stage4_pod_init(void *work);   /* 8C0BC754: the pod's start values (its node tree's hook) */
extern void stage4_pod_draw(void *work);   /* 8C0BC7C8 */
extern void stage4_pod_update(void *work); /* 8C0BC890 */
extern void stage4_pod_end(void *work);      /* 8C0BCA68: the task's end: model_nodes_close of the work's node tree */

/* 8C0BCA74: makes a pod for a part (side 0 or 1, index 0 to 3): its node tree, its end, its state (drawn 0, index, the
   part, the flip by index, the swing's place 0 and the timer), its hit object (obj_make) and its velocity and angle 0 */
void stage4_pod_make(Stage4Part *part, Uint8 side, Sint32 index)
{
    Uint8 *w = task_create(stage4_pod_update, stage4_pod_draw, 0x84, 3);
    ModelNode *nodes;
    Uint8 team;

    if (w != 0) {
        nodes = model_nodes_open(0x20006);
        *(void (**)(void *))((Uint8 *)nodes + 0x18) = stage4_pod_init;
        ((Task *)w - 1)->end = stage4_pod_end;
        *(ModelNode **)(w + 0x6C) = nodes;
        w[0x71] = 0;
        w[0x70] = (Uint8)index;
        *(Stage4Part **)(w + 0x68) = part;
        *w = 0;
        team = side ? 0x36 : 0x35;
        obj_make(w, (HitObj *)(w + 0x28), team, 0x3C, 1, &DAT_8c0f6a7c, &DAT_8c0f6a84);
        *(Float *)(w + 0x18) = 0.0f;
        *(Float *)(w + 0x14) = 0.0f;
        *(Float *)(w + 0x10) = 0.0f;
        *(Sint32 *)(w + 0x1C) = 0;
        *(Sint32 *)(w + 0x20) = 0;
        *(Sint32 *)(w + 0x24) = 0;
        if (w[0x70] == 0) {
            w[0x72] = 0;
        } else if (w[0x70] == 1) {
            w[0x72] = 1;
        } else if (w[0x70] == 2) {
            w[0x72] = 0;
        } else if (w[0x70] == 3) {
            w[0x72] = 1;
        }
    }
}
