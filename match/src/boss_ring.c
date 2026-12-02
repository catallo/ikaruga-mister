/* boss_ring.c: the big boss's ring of shooters (boss_ring.h): its place on the circle (boss_ring_place), its task
   (boss_ring_update: the shots and their follow while the boss fires, its box probed) and its make (boss_ring_make). */
#include "sdk.h"
#include "task.h"
#include "collide.h"
#include "area.h"
#include "follow_fx.h"
#include "big_boss.h"
#include "boss_shot.h"
#include "boss_ring.h"

extern NJS_POINT3 DAT_8c200e08;             /* 8C200E08: the big boss's centre (point_to_field, z zero) */
extern Float DAT_8c0f6ba4[8];               /* 8C0F6BA4: a ring's four points (its table when flag 0x80 is clear) */
extern Float DAT_8c0f6bc4[8];               /* 8C0F6BC4: a ring's four points (its table when flag 0x80 is set) */
extern Uint8 DAT_8c174e18;                  /* 8C174E18: the stage setting (0, 1, or other): picks the firing pattern */
extern Sint32 __l_mods(Sint32 a, Sint32 b); /* the compiler's signed remainder */

/* 8C0BE3AC: a ring's place: its angle is the core's (+0x10) plus its offset; its place is the big boss's centre plus 42.5
   round the circle at that angle (sine for x, cosine for y), z zero; its heading is 0x8000 less the angle */
void boss_ring_place(BossRing *r)
{
    Sint32 a = r->boss->core->unk_10 + r->offset;

    r->pos.x = njSin(a) * 42.5f + DAT_8c200e08.x;
    r->pos.y = njCos(a) * 42.5f + DAT_8c200e08.y;
    r->pos.z = 0.0f;
    r->heading = 0x8000 - a;
}

/* 8C0BE418: a ring's update. It ends when the big boss's flag +0x3F0 is clear. Else its place; while the boss's flag +0x47
   is set, every 8 frames it fires a shot (boss_shot_make, team 0x11 or 0x22) and a follow (kind 3): which side is picked by
   the stage setting and its count, and flipped by its flag bit 0. Then its box is turned by its heading and probed */
void boss_ring_update(void *work)
{
    BossRing *r = work;
    BigBoss *b = r->boss;
    Uint16 t;
    Sint32 side;

    if (b->flag_3f0 == 0) {
        task_end(work);
        return;
    }
    boss_ring_place(r);
    if (b->flag_47 != 0) {
        t = r->timer;
        r->timer = t + 1;
        if ((t & 7) == 0) {
            if (DAT_8c174e18 == 0) {
                side = r->flags & 1;
            } else if (DAT_8c174e18 == 1) {
                side = __l_mods((Uint16)r->count, 8) > 3;
                if ((r->flags & 1) != 0) {
                    side = !side;
                }
            } else {
                side = __l_mods((Uint16)r->count, 5) > 1;
                if ((r->flags & 1) != 0) {
                    side = !side;
                }
            }
            boss_shot_make(side ? 0x11 : 0x22, r, &r->pos, &r->heading, 0.25f);
            r->count = r->count + 1;
            if (side) {
                follow_create(3, 0x870000 | 0x1000000, r, &r->pos.x, 0, r->heading);
            } else {
                follow_create(3, 0x840000 | 0x1000000, r, &r->pos.x, 0, r->heading);
            }
        }
    }
    area_rotate(&r->box, r->table, r->heading);
    area_add(&r->pos.x, &r->box);
}

/* 8C0BE554: makes a ring for the big boss b (task boss_ring_update, no draw, list 1, work 0x5C): its boss, its flags and offset
   on the circle; its table of points (flag 0x80 picks the second), copied into its box, which is fitted, placed, and turned by
   its heading */
void boss_ring_make(BigBoss *boss, Sint32 offset, Uint8 flags)
{
    BossRing *r = task_create(boss_ring_update, 0, 0x5C, 1);
    Sint32 i;

    if (r != 0) {
        r->boss = boss;
        r->flags = flags;
        r->count = 0;
        r->timer = 0;
        r->offset = offset;
        if ((flags & 0x80) == 0) {
            r->table = DAT_8c0f6ba4;
        } else {
            r->table = DAT_8c0f6bc4;
        }
        for (i = 0; i < 8; i++) {
            r->pts[i] = r->table[i];
        }
        box_init((HitBox *)&r->box, r->pts, 4);
        boss_ring_place(r);
        area_rotate(&r->box, r->table, r->heading);
    }
}
