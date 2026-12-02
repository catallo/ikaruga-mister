/* boss2_spray.c: the sprays of the second boss's far pieces: a far piece (boss2_far_make, 0x44 extra) whose step is
   boss2_spray_update. Its speed starts down at 0.1 a frame; while it is above 40 (or culled) its counter room counts its
   frames, and every 32 frames it throws a spray (boss2_spray_spawn) from the place it had then. A spray (boss2_spray_child,
   a part_a of 4 bytes of room that keeps its owner's pointer) goes out sideways and turns round: its states run its
   speed across to rest, its angle to 0x8000, its speed down, and it ends when culled once it has come to rest. */
#include "sdk.h"
#include "task.h"
#include "part.h"
#include "area.h"
#include "collide.h"
#include "boss2_far.h"
#include "boss2_spray.h"

/* 8C0AB744: a spray's step: it moves by its velocity; its states (+0x68): 0 (while its owner lives) runs its speed across
   to +-0.25; 1 clears its flag bit 1 and goes to 2; 2 stops its speed across once it is within 2.5 of its place; 3 turns its
   angle toward 0x8000 by 0x400 a frame and, at 0x8000, drops its speed (-0.35) and goes to 4; 4 ends when culled */
Sint32 boss2_spray_child(void *work)
{
    PartA *w = work;
    Sint32 *rot;

    w->p.pos.x = w->p.pos.x + w->p.vel.x;
    w->p.pos.y = w->p.pos.y + w->p.vel.y;
    if (w->unk_68 > 4) {
        return 0;
    }
    switch (w->unk_68) {
    case 0:
        if (*(Uint8 *)((Uint8 *)*(void **)w->extra - 0x17) != 0) {
            return 1;
        }
        if (w->p.vel.x > 0.0f) {
            w->p.vel.x = w->p.vel.x - 0.04f;
            if (w->p.vel.x < 0.25f) {
                w->p.vel.x = 0.25f;
                w->unk_68 = w->unk_68 + 1;
            }
        } else {
            w->p.vel.x = w->p.vel.x + 0.04f;
            if (w->p.vel.x > -0.25f) {
                w->p.vel.x = -0.25f;
                w->unk_68 = w->unk_68 + 1;
            }
        }
        return 0;
    case 1:
        w->flags = w->flags & 0xFD;
        w->unk_68 = w->unk_68 + 1;
        /* falls through */
    case 2:
        if (w->p.vel.x < 0.0f) {
            if (w->p.pos.x > 2.5f) {
                return 0;
            }
        } else if (w->p.pos.x < -2.5f) {
            return 0;
        }
        w->p.vel.x = 0.0f;
        w->unk_68 = w->unk_68 + 1;
        return 0;
    case 3:
        rot = (Sint32 *)&w->p.rot_y;
        if (*rot < 0x8000) {
            *rot = *rot + 0x400;
        } else {
            *rot = *rot - 0x400;
        }
        if (*rot == 0x8000) {
            w->p.vel.y = -0.35f;
            w->unk_68 = w->unk_68 + 1;
        }
        return w->p.culled != 0;
    default:
        return w->p.culled != 0;
    }
}

/* 8C0AB8DC: throws a spray: a part_a of 4 bytes of room made from src (the far piece's counter room, its place kept
   there), its step boss2_spray_child, its speed across the speed kept in src (+0x18, +-1), down 0.1 a frame, its flag
   bit 1 kept, and its owner's pointer in its room */
void boss2_spray_spawn(Sint32 *src, void *owner)
{
    PartA *c = part_a_make(src, 4);

    if (c != 0) {
        c->step = boss2_spray_child;
        c->p.vel.x = *(Float *)((Uint8 *)src + 0x18);
        c->p.vel.y = -0.1f;
        c->p.vel.z = 0.0f;
        c->flags = c->flags & 2;
        *(void **)c->extra = owner;
    }
}

/* 8C0AB940: a spray's far piece step: while it is above 0 (or culled), its counter room (+0xD0) counts its frames: at the
   first (state 0) it goes to state 1 once it is below 40; in state 1 every 32 frames its place is kept in the room and a
   spray is thrown (boss2_spray_spawn) and the count starts again; its height goes down by its speed. Ends (1) when it is
   below 0 and its draw was culled */
Sint32 boss2_spray_update(void *work)
{
    Boss2Far *w = work;
    Uint16 *cnt;
    Sint16 n;

    if (0.0f <= w->p.pos.y || w->p.culled == 0) {
        cnt = *(Uint16 **)((Uint8 *)w + 0xD0);
        if (w->state == 0) {
            if (w->p.pos.y < 40.0f) {
                w->state = w->state + 1;
            }
        } else if (w->state == 1) {
            n = *cnt;
            *cnt = n + 1;
            if ((Sint16)(n + 1) == 0x20) {
                *(Uint32 *)(cnt + 2) = *(Uint32 *)&w->p.pos.x;
                *(Uint32 *)(cnt + 4) = *(Uint32 *)&w->p.pos.y;
                *(Uint32 *)(cnt + 6) = *(Uint32 *)&w->p.pos.z;
                boss2_spray_spawn((Sint32 *)((Uint8 *)cnt + 4), w);
                *cnt = 0;
            }
        }
        w->p.pos.y = w->p.pos.y + w->p.vel.y;
        return 0;
    }
    return 1;
}

/* 8C0AB9E8: makes a far piece that sprays (boss2_far_make, 0x44 extra) from the spec: its step boss2_spray_update, its speed
   (0, -0.1, 0), its counter room: the spec's +0x3A as its start, the speed across (0xC000 or 0x4000 by the spec's +0x39),
   its speed sign (+-1 float) and its flag from the spec's +0x38. Returns it (0 when there is no room) */
Boss2Far *boss2_spray_make(Sint32 *spec)
{
    Boss2Far *w = boss2_far_make(spec, 0x44);
    Uint16 *cnt;

    if (w != 0) {
        w->step = boss2_spray_update;
        w->p.vel.x = 0.0f;
        w->p.vel.y = -0.1f;
        w->p.vel.z = 0.0f;
        cnt = *(Uint16 **)((Uint8 *)w + 0xD0);
        *cnt = *(Uint8 *)((Uint8 *)spec + 0x3A);
        cnt[8] = 0;
        cnt[9] = 0;
        *(Sint32 *)(cnt + 10) = *(Uint8 *)((Uint8 *)spec + 0x39) == 0 ? 0xC000 : 0x4000;
        cnt[12] = 0;
        cnt[13] = 0;
        *(Float *)(cnt + 14) = *(Uint8 *)((Uint8 *)spec + 0x39) == 0 ? 1.0f : -1.0f;
        *(Uint8 *)(cnt + 30) = *(Uint8 *)((Uint8 *)spec + 0x38);
    }
    return w;
}
