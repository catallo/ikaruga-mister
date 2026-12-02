/* boss2_drop.c: a drop of the second boss's far pieces: a far piece (boss2_far_make, 0x44 extra) whose step is
   boss2_drop_update. Its speed starts down at 0.1 a frame; when it is below 60 once, its counter runs; when the counter
   comes round to 0 with its state at 1, it throws a drop (boss2_drop_spawn) at its place. A drop (boss2_drop_child, a
   part_a of 4 bytes of room that keeps its owner's pointer) moves across by its speed, its speed turns toward 0.15
   (+-0.04 a frame), and it ends when its owner has ended, or when it is culled below 37.5 or in an area. */
#include "sdk.h"
#include "task.h"
#include "part.h"
#include "area.h"
#include "collide.h"
#include "boss2_far.h"
#include "boss2_drop.h"

/* 8C0AB48C: a drop's step: it moves by its velocity; while its owner is alive its speed turns toward +-0.15 (state 0,
   then its flag bit 1 is cleared and it waits in state 2 until it is culled below 37.5 or in an area, which ends it) */
Sint32 boss2_drop_child(void *work)
{
    PartA *w = work;

    w->p.pos.x = w->p.pos.x + w->p.vel.x;
    w->p.pos.y = w->p.pos.y + w->p.vel.y;
    if (w->unk_68 == 0) {
        if (*(Uint8 *)((Uint8 *)*(void **)w->extra - 0x17) != 0) {
            return 1;
        }
        if (w->p.vel.x <= 0.0f) {
            w->p.vel.x = w->p.vel.x + 0.04f;
            if (-0.15f < w->p.vel.x) {
                w->p.vel.x = -0.15f;
                w->unk_68 = w->unk_68 + 1;
            }
        } else {
            w->p.vel.x = w->p.vel.x - 0.04f;
            if (w->p.vel.x < 0.15f) {
                w->p.vel.x = 0.15f;
                w->unk_68 = w->unk_68 + 1;
            }
        }
    } else {
        if (w->unk_68 == 1) {
            w->flags = w->flags & 0xFD;
            w->unk_68 = w->unk_68 + 1;
        } else if (w->unk_68 != 2) {
            return 0;
        }
        if (w->p.pos.y < 37.5f && w->p.culled != 0) {
            return 1;
        }
        if (area_probe(&w->p.pos.x) != 0) {
            return 1;
        }
    }
    return 0;
}

/* 8C0AB584: throws a drop: a part_a of 4 bytes of room made from src (the far piece's counter room, its place kept
   there), its step boss2_drop_child, its speed across the speed kept in src (+0x18, +-1), down 0.1 a frame, its flag
   bit 1 kept, and its owner's pointer in its room */
void boss2_drop_spawn(Sint32 *src, void *owner)
{
    PartA *c = part_a_make(src, 4);

    if (c != 0) {
        c->step = boss2_drop_child;
        c->p.vel.x = *(Float *)((Uint8 *)src + 0x18);
        c->p.vel.y = -0.1f;
        c->p.vel.z = 0.0f;
        c->flags = c->flags & 2;
        *(void **)c->extra = owner;
    }
}

/* 8C0AB5E8: a drop's far piece step: while it is above 0 (or culled), its counter room (+0xD0) counts its frames (to 90,
   then 0); at a frame count below 60 its state goes up once; a drop is thrown (boss2_drop_spawn) when its state is 1 and its
   counter is 0; its height goes down by its speed. Ends (1) when it is below 0 and its draw was culled */
Sint32 boss2_drop_update(void *work)
{
    Boss2Far *w = work;
    Uint16 *cnt;

    if (0.0f <= w->p.pos.y || w->p.culled == 0) {
        cnt = *(Uint16 **)((Uint8 *)w + 0xD0);
        if (w->state == 0) {
            if (w->p.pos.y < 60.0f) {
                w->state = w->state + 1;
            }
        } else if (w->state == 1 && *cnt == 0) {
            *(Uint32 *)(cnt + 2) = *(Uint32 *)&w->p.pos.x;
            *(Uint32 *)(cnt + 4) = *(Uint32 *)&w->p.pos.y;
            *(Uint32 *)(cnt + 6) = *(Uint32 *)&w->p.pos.z;
            boss2_drop_spawn((Sint32 *)((Uint8 *)cnt + 4), w);
        }
        w->p.pos.y = w->p.pos.y + w->p.vel.y;
        *cnt = *cnt + 1;
        if (*cnt == 0x5A) {
            *cnt = 0;
        }
        return 0;
    }
    return 1;
}

/* 8C0AB69C: makes a far piece that drops (boss2_far_make, 0x44 extra) from the spec: its step boss2_drop_update, its speed
   (0, -0.1, 0), its counter room: the counter at 0, the spec's +0x3A as its start, the speed across (+-0x4000) by the spec's
   +0x39, its speed sign (+-1 float) and its flag from the spec's +0x38. Returns it (0 when there is no room) */
Boss2Far *boss2_drop_make(Sint32 *spec)
{
    Boss2Far *w = boss2_far_make(spec, 0x44);
    Uint16 *cnt;

    if (w != 0) {
        w->step = boss2_drop_update;
        w->p.vel.x = 0.0f;
        w->p.vel.y = -0.1f;
        w->p.vel.z = 0.0f;
        cnt = *(Uint16 **)((Uint8 *)w + 0xD0);
        *cnt = 0;
        cnt[8] = 0;
        cnt[9] = 0;
        *(Sint32 *)(cnt + 10) = *(Uint8 *)((Uint8 *)spec + 0x39) == 0 ? (Sint32)0xFFFFC000 : 0x4000;
        cnt[12] = 0;
        cnt[13] = 0;
        *(Float *)(cnt + 14) = *(Uint8 *)((Uint8 *)spec + 0x39) == 0 ? 1.0f : -1.0f;
        *(Uint8 *)(cnt + 30) = *(Uint8 *)((Uint8 *)spec + 0x38);
        *cnt = *(Uint8 *)((Uint8 *)spec + 0x3A);
    }
    return w;
}
