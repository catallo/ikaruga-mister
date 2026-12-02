/* wheel_make.c: the boss wheel's make (wheel_make) and its end (wheel_end). The wheel turns round the boss core: it has
   five arms, each with its model (model_nodes_open 0x20003, kept at +0x208), a hit object, and five shot boxes (box_init
   on 7 points each, copied from the game's table). */
#include "sdk.h"
#include "task.h"
#include "collide.h"
#include "object.h"
#include "model.h"
#include "boss_core.h"
#include "boss_wheel.h"
#include "wheel_make.h"

extern void FUN_8c0ba398(void *work);          /* 8C0BA398: the wheel's update (not in this file) */
extern void FUN_8c0b9418(void *work);          /* 8C0B9418: the wheel's draw (not named yet) */
extern Uint32 DAT_8c0f69a0[14];                /* 8C0F69A0: the seven points (floats) each arm's box starts with */
extern HitPart DAT_8c0f69fc[];                 /* 8C0F69FC: the hit object's first bounds of parts */
extern HitPart DAT_8c0f6a04[];                 /* 8C0F6A04: and its second */

/* 8C0BB3A8: the wheel's end: the five arms' model nodes are closed (work + 0x208, four bytes each) */
void wheel_end(void *work)
{
    Uint8 i;
    Sint32 off;

    for (i = 0, off = 0; i < 5; i++, off += 4) {
        model_nodes_close(*(ModelNode **)((Uint8 *)work + 0x208 + off));
    }
}

/* 8C0BB3EC: makes the boss wheel on a core (task list 1, work 0x7BC; update FUN_8c0ba398, draw FUN_8c0b9418): the core
   in its first word; the five arms' model nodes; the end; its place's z 0; its hit object (team 0x35, 100 hit points, power
   1, bit 1 of its flags); the arms cleared and lit; the wheel's turn 0 and angle -0x800; the points of its five boxes (14
   floats each, from the table), boxes fitted */
void wheel_make(BossCore *core)
{
    BossWheel *w = task_create(FUN_8c0ba398, FUN_8c0b9418, 0x7BC, 1);
    Uint8 i;
    Uint8 j;
    Uint8 k;
    Uint32 *pts;

    if (w == 0) {
        return;
    }
    w->core = core;
    for (i = 0; i < 5; i++) {
        *(ModelNode **)((Uint8 *)w + 0x208 + 4 * i) = model_nodes_open(0x20003);
    }
    ((Uint8 *)w)[4] = 0xFF;
    ((Task *)w - 1)->end = wheel_end;
    w->pos.z = 0.0f;
    obj_init(&w->hit, 0x35, 100, 1, DAT_8c0f69fc, DAT_8c0f6a04);
    *(Uint16 *)&w->hit |= 2;
    ((Uint8 *)w)[5] = 0;
    for (i = 0; i < 5; i++) {
        w->rad[i] = 0.0f;
        w->ang[i] = 0.0f;
        w->yoff[i] = 0.0f;
        w->lit[i] = 1;
    }
    ((Uint8 *)w)[0x180] = 0;
    ((Uint8 *)w)[9] = 0;
    w->hit_on = 0;
    ((Uint8 *)w)[0x3B1] = 0;
    w->turn = 0;
    *(Sint32 *)((Uint8 *)w + 0x1C) = 0;
    w->angle = -0x800;
    *(Sint32 *)((Uint8 *)w + 0x24) = 0;
    ((Uint8 *)w)[6] = 0;
    *(Uint16 *)((Uint8 *)w + 0x2A) = 0;
    *(Float *)((Uint8 *)w + 0x194) = 0.0f;
    *(Float *)((Uint8 *)w + 0x190) = 0.0f;
    *(Float *)((Uint8 *)w + 0x18C) = 0.0f;
    for (k = 0; k < 16; k += 2) {
        *(Sint32 *)((Uint8 *)w + 0x138 + 4 * k) = 0;
        *(Sint32 *)((Uint8 *)w + 0x13C + 4 * k) = 0;
    }
    for (j = 0; j < 5; j++) {
        Uint32 *src = DAT_8c0f69a0;

        pts = (Uint32 *)((Uint8 *)w + 0x21C + 0x38 * j);
        for (i = 0; i < 14; i++) {
            pts[i] = src[i];
        }
        box_init((HitBox *)((Uint8 *)w + 0x334 + 24 * j), (Float *)pts, 7);
    }
}
