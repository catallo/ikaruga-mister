/* turn_drop_emit.c: the emitter of turning drops. Every 17 frames (a cycle) it drops two turning drops (match/src/
   turn_drop.c) from x = +20 and x = -20 at height 40, falling at 0.5 a frame; three cycles of seven drop a pair each,
   then four wait, and the side flips; it ends after 21 pairs. */
#include "sdk.h"
#include "task.h"
#include "part.h"
#include "turn_drop.h"
#include "turn_drop_emit.h"

/* 8C0AE274: makes a turning drop from the record src (part_c_make, room for its TurnFx): its step turn_drop_step, its
   velocity from the record (+0x18, +0x1C, +0x20). Returns the drop or 0 */
PartC *turn_drop_make(Sint32 *src)
{
    PartC *c = part_c_make(src, 8);
    Float *s = (Float *)src;

    if (c != 0) {
        c->step = turn_drop_step;
        c->p.vel.x = s[6];
        c->p.vel.y = s[7];
        c->p.vel.z = s[8];
    }
    return c;
}

/* 8C0AE2C0: the emitter's step. A cycle of 17 frames: in cycles 0 to 2 it makes the drops at +20 and -20 (the record's
   kind is the side); the pair count goes up, and at 21 pairs it ends. In cycles 3 to 6 it only counts; after cycle 6
   the side flips. */
void turn_drop_emit_step(void *work)
{
    TurnEmit *e = work;
    Uint16 n = e->count;

    e->count = n + 1;
    if (n == 16) {
        if (e->cycle < 3) {
            e->kind = e->side;
            e->init_x = e->spawn_x;
            turn_drop_make((Sint32 *)&e->init_x);
            e->kind = e->side;
            e->init_x = -e->spawn_x;
            turn_drop_make((Sint32 *)&e->init_x);
            e->cycle = e->cycle + 1;
            e->frame = e->frame + 1;
            if (e->frame == 0x15) {
                task_end(work);
                return;
            }
        } else {
            e->cycle = e->cycle + 1;
            if (e->cycle == 7) {
                e->cycle = 0;
                e->side = e->side ^ 1;
            }
        }
        e->count = 0;
    }
}

/* 8C0AE354: makes the emitter (its step turn_drop_emit_step, 0x4C bytes, list 3): at (20, 40, 0) with speed (0, -0.5, 0),
   side 0, the frame and the cycle at 0. Returns it, or 0 when there is no room */
TurnEmit *turn_drop_emit_make(void)
{
    TurnEmit *e = task_create(turn_drop_emit_step, 0, 0x4C, 3);

    if (e != 0) {
        e->count = 0;
        e->cycle = 0;
        e->spawn_x = 20.0f;
        e->init_x = 0.0f;
        e->init_y = 40.0f;
        e->init_z = 0.0f;
        e->unk_18 = 0;
        e->unk_1c = 0x8000;
        e->unk_20 = 0;
        e->kind = 0;
        e->vel_y = -0.5f;
        e->vel_x = 0.0f;
        e->vel_z = 0.0f;
        e->side = 0;
        e->frame = 0;
    }
    return e;
}
