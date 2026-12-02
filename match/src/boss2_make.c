/* boss2_make.c: the maker of the second boss (task boss2_update, draw 8C0A2064, work 0x7A8, list 3). It opens the
   boss's five node trees (models 4:0 and 4:4 to 4:7) and gives some of their nodes draw and before routines, makes
   the boss's hit objects (+0x194, +0x1D4, +0x214, +0x254, +0x294, +0x2D4, +0x314), clears the work, makes the two
   side pieces and sets how hurt the boss starts by the difficulty. */
#include "sdk.h"
#include "task.h"
#include "collide.h"
#include "object.h"
#include "model.h"
#include "script.h"
#include "ship_emit.h"
#include "stage2.h"
#include "boss2_arm.h"
#include "boss2_main.h"
#include "boss2_make.h"

extern Uint8 DAT_8c174e18;                          /* 8C174E18: the difficulty (0 normal, 1 and 2 hard) */
extern void LAB_8c042cda(NJS_CNK_MODEL *model);     /* 8C042CDA: a node's draw */
extern void boss2_node5_before(void *arg);                /* 8C0A19E0: node 5's before: njGetMatrix into +0x4E8 */
extern void boss2_node8_before(void *arg);                /* 8C0A1B0C: node 8's before: +0x528 */
extern void boss2_node6_before(void *arg);                /* 8C0A1CAC: node 6's before: +0x468 */
extern void boss2_node7_before(void *arg);                /* 8C0A1DD4: node 7's before: +0x4A8 */
extern void boss2_node1_before(void *arg);                /* 8C0A1EC0: node 1's before: njScale(1, 1, 0) */
extern void boss2_node2_before(void *arg);                /* 8C0A1ED0: node 2's before: the same */
extern void boss2_node0_before(void *arg);                /* 8C0A1EE0: node 0's before: njGetMatrix into +0x3A8 */
extern HitPart DAT_8c0e817c[];                      /* 8C0E817C */
extern HitPart DAT_8c0e8184[];
extern HitPart DAT_8c0e81ac[];
extern HitPart DAT_8c0e81dc[];
extern HitPart DAT_8c0e820c[];
extern HitPart DAT_8c0e823c[];
extern HitPart DAT_8c0e828c[];
extern HitPart DAT_8c0e82ec[];
extern HitPart DAT_8c0e838c[];
extern HitPart DAT_8c0e844c[];

/* a word of the work by its offset (the fields not named in Boss2): the game clears them as ints or as floats */
#define W32(o) (*(Sint32 *)((Uint8 *)w + (o)))
#define WF(o) (*(Float *)((Uint8 *)w + (o)))
#define W16(o) (*(Sint16 *)((Uint8 *)w + (o)))
#define HIT(o) ((HitObj *)((Uint8 *)w + (o)))

/* 8C0A49AC: makes the second boss */
void boss2_make(void)
{
    Boss2 *w = task_create(boss2_update, (void (*)(void *))ship_draw, 0x7A8, 3);
    Sint32 hp;

    if (w == 0) {
        return;
    }
    w->obj[0] = (Boss2Obj *)model_nodes_open(0x40000);
    ((ModelNode *)w->obj[0])[0].before = boss2_node0_before;
    ((ModelNode *)w->obj[0])[1].draw = LAB_8c042cda;
    ((ModelNode *)w->obj[0])[1].before = boss2_node1_before;
    ((ModelNode *)w->obj[0])[2].draw = LAB_8c042cda;
    ((ModelNode *)w->obj[0])[2].before = boss2_node2_before;
    ((ModelNode *)w->obj[0])[5].before = boss2_node5_before;
    ((ModelNode *)w->obj[0])[6].before = boss2_node6_before;
    ((ModelNode *)w->obj[0])[7].before = boss2_node7_before;
    ((ModelNode *)w->obj[0])[8].before = boss2_node8_before;
    ((Task *)w - 1)->end = boss2_free;
    w->port = -1;
    obj_init(HIT(0x194), 0x37, 400, 1, DAT_8c0e817c, DAT_8c0e8184);
    HIT(0x194)->kind = HIT(0x194)->kind | 2;
    if (stage_state_q.unk_18 != 0) {
        hp = 900;
    } else {
        hp = 600;
    }
    obj_make(w, HIT(0x1D4), 0x35, hp, 1, DAT_8c0e81ac, DAT_8c0e81dc);
    obj_make(w, HIT(0x214), 0x36, hp, 1, DAT_8c0e820c, DAT_8c0e823c);
    w->obj[1] = (Boss2Obj *)model_nodes_open(0x40004);
    ((ModelNode *)w->obj[1])[2].before = (void (*)(void *))stage2_part_b0_hit;
    obj_init(HIT(0x254), 0x35, 200, 1, DAT_8c0e828c, DAT_8c0e82ec);
    HIT(0x254)->kind = HIT(0x254)->kind | 2;
    w->obj[2] = (Boss2Obj *)model_nodes_open(0x40005);
    ((ModelNode *)w->obj[2])[2].before = (void (*)(void *))stage2_part_b1_hit;
    obj_init(HIT(0x294), 0x36, 200, 1, DAT_8c0e828c, DAT_8c0e82ec);
    HIT(0x294)->kind = HIT(0x294)->kind | 2;
    w->obj[3] = (Boss2Obj *)model_nodes_open(0x40006);
    ((ModelNode *)w->obj[3])[1].before = (void (*)(void *))stage2_part_a0_hit;
    obj_init(HIT(0x2D4), 0x35, 400, 1, DAT_8c0e838c, DAT_8c0e844c);
    HIT(0x2D4)->kind = HIT(0x2D4)->kind | 2;
    w->obj[4] = (Boss2Obj *)model_nodes_open(0x40007);
    ((ModelNode *)w->obj[4])[1].before = (void (*)(void *))stage2_part_a1_hit;
    obj_init(HIT(0x314), 0x36, 400, 1, DAT_8c0e838c, DAT_8c0e844c);
    HIT(0x314)->kind = HIT(0x314)->kind | 2;
    w->timer_on = 0;
    w->timer_end = 0;
    w->state = 0;
    w->next = 0;
    w->shot_wait = 0;
    w->shots = 0;
    w->timer = 0;
    WF(0x120) = -72.5f;
    WF(0x124) = -30.0f;
    WF(0x128) = -30.0f;
    W32(0x134) = 0;
    W32(0x130) = 0;
    W32(0x12C) = 0;
    WF(0x140) = 0.0f;
    WF(0x13C) = 0.0f;
    WF(0x138) = 0.0f;
    w->done_b = 0;
    w->done_a = 0;
    w->unk_02[1] = 0;
    w->unk_02[0] = 0;
    w->hit_b = 0;
    w->hit_a = 0;
    w->motion = 2;
    w->mflags = 1;
    WF(0x144) = 0.0f;
    WF(0x158) = 1.0f;
    w->mend = 0;
    w->mend_ab = 0;
    WF(0x148) = 0.0f;
    WF(0x14C) = 0.0f;
    WF(0x15C) = 0.0f;
    w->mend_cd = 0;
    WF(0x150) = 0.0f;
    WF(0x154) = 0.0f;
    WF(0x160) = 0.0f;
    W32(0x174) = 0;
    WF(0x16C) = 0.0f;
    WF(0x170) = 0.0f;
    WF(0x164) = 0.0f;
    WF(0x168) = 0.0f;
    w->part_d = 0;
    w->part_c = 0;
    W16(0x18) = 0;
    W16(0x16) = 0;
    WF(0x30) = 0.0f;
    WF(0x2C) = 0.0f;
    WF(0x28) = 0.0f;
    WF(0x24) = 0.0f;
    WF(0x20) = 0.0f;
    WF(0x1C) = 0.0f;
    WF(0x48) = 0.0f;
    WF(0x44) = 0.0f;
    WF(0x40) = 0.0f;
    WF(0x3C) = 0.0f;
    WF(0x38) = 0.0f;
    WF(0x34) = 0.0f;
    W32(0x60) = 0;
    W32(0x5C) = 0;
    W32(0x58) = 0;
    W32(0x54) = 0;
    W32(0x50) = 0;
    W32(0x4C) = 0;
    w->part_f = 0;
    w->part_e = 0;
    W16(0x98) = 0;
    W16(0x96) = 0;
    WF(0xB0) = 0.0f;
    WF(0xAC) = 0.0f;
    WF(0xA8) = 0.0f;
    WF(0xA4) = 0.0f;
    WF(0xA0) = 0.0f;
    WF(0x9C) = 0.0f;
    WF(0xC8) = 0.0f;
    WF(0xC4) = 0.0f;
    WF(0xC0) = 0.0f;
    WF(0xBC) = 0.0f;
    WF(0xB8) = 0.0f;
    WF(0xB4) = 0.0f;
    W32(0xE0) = 0;
    W32(0xDC) = 0;
    W32(0xD8) = 0;
    W32(0xD4) = 0;
    W32(0xD0) = 0;
    W32(0xCC) = 0;
    w->round = 0;
    w->closing = 0;
    W16(0x190) = 0;
    boss2_arm_create((Boss2Host *)w, 0);
    boss2_arm_create((Boss2Host *)w, 1);
    if (DAT_8c174e18 == 0) {
        w->hurt = 4;
    } else if (DAT_8c174e18 == 1) {
        w->hurt = 2;
    } else {
        w->hurt = 0;
    }
}
