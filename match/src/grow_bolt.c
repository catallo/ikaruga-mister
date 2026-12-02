/* grow_bolt.c: a bolt that grows (grow_bolt.h): made on list 4 with its update 8C0C9F54 and its draw 8C0C9EAC. */
#include "sdk.h"
#include "task.h"
#include "object.h"
#include "grow_bolt.h"

extern void FUN_8c0c9f54(void *work);                          /* 8C0C9F54: a grow bolt's update (not written here) */
extern void FUN_8c0c9eac(void *work);                          /* 8C0C9EAC: its draw (not written here) */
extern Uint32 rand16(void);                                    /* 8C079530 */
extern HitPart DAT_8c1146d8[];                                 /* 8C1146D8: the bounds of parts (no parts: the same twice) */

/* 8C0CA104: makes a grow bolt (task 8C0C9F54, its draw 8C0C9EAC, work 0x74, list 4): its place from pos, the hit object of
   team (obj_init: hp 1, power 1, no parts), its counter (rand16 & 7), frame 0xFF, its param6 and kind. Returns it, or 0 */
GrowBolt *grow_bolt_make(Uint32 team, NJS_POINT2 *pos, Uint16 param6, Sint32 kind)
{
    GrowBolt *b = task_create(FUN_8c0c9f54, FUN_8c0c9eac, 0x74, 4);

    if (b != 0) {
        b->x = pos->x;
        b->y = pos->y;
        b->unk_08 = 0.0f;
        b->vel[0] = 0.0f;
        b->vel[1] = 0.0f;
        b->vel[2] = 0.0f;
        b->bound = 0.0f;
        obj_init((HitObj *)b->anim, team, 1, 1, DAT_8c1146d8, DAT_8c1146d8);
        b->flags = ((b->anim[2] & 1) == 0) << 16 | 0x20800000;
        b->kind = kind;
        b->counter = rand16() & 7;
        b->unk_62 = 0;
        b->frame = 0xFF;
        b->param6 = param6;
    }
    return b;
}
