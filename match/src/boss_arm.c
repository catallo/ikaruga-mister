/* boss_arm.c: the big boss's three arms (boss_arm.h): the arms' task (boss_arms_update, list 1, a 4-byte work holding the
   boss) places each arm on a circle of radius 5.5 round the point 8C200DFC, and turns each arm's area by the boss's angle;
   boss_arms_make makes that task; boss_arm_make makes an arm's four pieces (obj_make); boss_arm_draw draws an arm (its
   models, turned about X) and adds the pieces it still has to the hit list (3) while the boss is alive. */
#include "sdk.h"
#include "task.h"
#include "collide.h"
#include "model.h"
#include "object.h"
#include "area.h"
#include "ikmath.h"
#include "boss_arm.h"

extern NJS_POINT2 DAT_8c200dfc;             /* 8C200DFC: the circle's centre (x, y) */
extern Float DAT_8c200e08[3];               /* 8C200E08: the place the arms' area is probed at */
extern Sint32 DAT_8c0f6b60[4];              /* 8C0F6B60: the arms' four models (their ids) */
extern HitPart *PTR_8c0f6b40[4];            /* 8C0F6B40: each piece's first parts (pointers) */
extern HitPart *PTR_8c0f6b50[4];            /* 8C0F6B50: each piece's second parts (pointers) */

/* 8C0BD010: the arms' task (work: a pointer to the boss). When the boss's flag at +0x3F0 is clear the task ends. Else the
   boss's area at +0x474 is added at DAT_8c200e08, and each of the three arms, in turn, is placed on the circle: its point
   (x = centre x less sin of its angle times 5.5, y = centre y plus cos times 5.5, z 0), its angle going on by 0x5555; its
   area is turned by the boss's angle from its source box and added at the point. The first angle is the boss's plus 0x2AAA */
void boss_arms_update(void *work)
{
    Uint8 *obj = *(Uint8 **)work;
    Sint32 angle;
    Sint32 i;
    Float *pos;

    if (obj[0x3F0] == 0) {
        task_end(work);
        return;
    }
    area_add(DAT_8c200e08, (Area *)(obj + 0x474));
    angle = *(Sint32 *)(obj + 0x3EC) + 0x2AAA;
    for (i = 0; i < 3; i++) {
        pos = (Float *)(obj + 0x48C + 12 * i);
        pos[0] = DAT_8c200dfc.x - njSin(angle) * 5.5f;
        pos[1] = njCos(angle) * 5.5f + DAT_8c200dfc.y;
        angle = angle + 0x5555;
        pos[2] = 0.0f;
        area_rotate((Area *)(obj + 0x630 + 0x18 * i), (Float *)(obj + 0x4B0 + 0x40 * i), *(Sint32 *)(obj + 0x3EC));
        area_add(pos, (Area *)(obj + 0x630 + 0x18 * i));
    }
}

/* 8C0BD160: makes the arms' task (list 1, a 4-byte work) for a boss: the work holds the boss */
void boss_arms_make(void *boss)
{
    void **w = task_create(boss_arms_update, 0, 4, 1);

    if (w != 0) {
        *w = boss;
    }
}

/* 8C0BD188: makes an arm's four pieces: each a hit object made by obj_make (the boss as its work, team 0x35 for even and
   0x36 for odd pieces, hp 0x50, power 1, its parts from the tables at 8C0F6B40 and 8C0F6B50), with kind 0x82; the arm's
   count 0, its float 0 and its four angles 0 */
void boss_arm_make(void *boss, BossArm *arm)
{
    Sint32 i;
    Uint8 team;

    arm->count = 0;
    arm->unk_04 = 0.0f;
    for (i = 0; i < 4; i++) {
        arm->angle[i] = 0;
        if ((i & 1) == 0) {
            team = 0x35;
        } else {
            team = 0x36;
        }
        obj_make(boss, &arm->piece[i], team, 0x50, 1, PTR_8c0f6b40[i], PTR_8c0f6b50[i]);
        arm->piece[i].kind = 0x82;
    }
}

/* 8C0BD21C: an arm's draw: its first count + 1 pieces (up to 3) are drawn, each model (the four ids at 8C0F6B60) in the
   matrix turned about X by its angle; then, while the boss's flag at +0x3F0 is set and the arm has pieces lost, the
   pieces it has left are hit-listed (3) */
void boss_arm_draw(void *boss, BossArm *arm)
{
    Sint32 ids[4];
    Sint32 i;
    Sint32 last;
    Sint32 count;

    ids[0] = DAT_8c0f6b60[0];
    ids[1] = DAT_8c0f6b60[1];
    ids[2] = DAT_8c0f6b60[2];
    ids[3] = DAT_8c0f6b60[3];
    last = arm->count + 1;
    if (last > 3) {
        last = 3;
    }
    for (i = 0; i <= last; i++) {
        njPushMatrixEx();
        njRotateX(0, arm->angle[i]);
        model_draw(0x48000000, ids[i]);
        njPopMatrixEx();
    }
    count = arm->count;
    if (count != 4 && ((Uint8 *)boss)[0x3F0] != 0 && count < 4) {
        do {
            hit_list_add(3, &arm->piece[count]);
            count = count + 1;
        } while (count < 4);
    }
}
