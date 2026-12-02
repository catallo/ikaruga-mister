/* spark_stream.c: the streams of sparks (spark_stream.h). An emitter (spark_stream_make, from a record) runs a count of frames
   (its limit), and every count frames (a batch) makes parts: spark_stream_update gives each a speed (random ones, or a turn of
   the angle, by its mode), keeps it only when it is far enough from the middle, and makes it with spark_stream_part. A part
   is a family A part whose step (spark_stream_part_step) waits, then flies out at its aim angle, and makes a rising spark
   (spark_rise_make) when it starts. */
#include "sdk.h"
#include "task.h"
#include "part.h"
#include "player_update.h"
#include "script.h"
#include "aim.h"
#include "ikmath.h"
#include "spark_rise.h"
#include "spark_stream.h"

extern Float rand_f(void);                     /* 8C07954C: -1 to 1 */
extern Uint8 DAT_8c174e18;                     /* 8C174E18: the difficulty (0 normal) */

/* 8C0C2C48: an emitter from the record (its place-free data): its task on list 3 (work 0x54, no draw); its mode (+0x3B),
   its limit (the float at +0x18, as a short), its counts (+0x39 and +0x3A: in normal play each times 3 / 2), its turn
   angle and step (+0x0C, +0x10), and its part's kind (+0x38). Its speeds and the rest are zero. Returns it, or 0 */
SprayEm *spark_stream_make(Uint8 *rec)
{
    SprayEm *e;

    e = (SprayEm *)task_create(spark_stream_update, 0, 0x54, 3);
    if (e != 0) {
        e->mode = rec[0x3B];
        e->limit = (Uint16)(Sint16)*(Float *)(rec + 0x18);
        e->spread_b = rec[0x3A];
        e->count = rec[0x39];
        e->batch = 0;
        e->frame = 0;
        e->n = 0;
        if (DAT_8c174e18 == 0) {
            e->count = (Uint8)(e->count * 3);
            e->count = (Uint8)(e->count / 2);
            e->spread_b = (Uint8)(e->spread_b * 3);
            e->spread_b = (Uint8)(e->spread_b / 2);
        }
        e->angle = *(Sint32 *)(rec + 0x0C);
        e->turn = *(Sint32 *)(rec + 0x10);
        e->init.speed[0] = 0.0f;
        e->init.speed[1] = 0.0f;
        e->init.unk_08[0] = 0.0f;
        e->init.unk_08[1] = 0.0f;
        e->init.unk_10[0] = 0.0f;
        e->init.unk_10[1] = 0.0f;
        e->init.unk_18 = 0.0f;
        e->init.unk_1c = -0.5f;
        e->init.unk_20 = 0.0f;
        e->init.kind = rec[0x38];
    }
    return e;
}

/* 8C0C2AA4: an emitter's update. In the stage's flag 4 (no joining) and in normal play the counts are three halves; the
   frame count goes up, and at the count a batch: in mode 0 each part's speed is rand_f (27.5 across, 37.5 up, or the height
   of a ship on every 8th batch) and it is made only when aim_beyond (625) says the place is far enough from the middle (up to
   33 tries); in mode 1 the speed is turned round by the angle (sin * 27.5, cos * 37.5) and the angle goes on by the turn; the
   part is made. Then the batch goes up. Each frame the count goes on: past the limit the emitter ends (mode 0 once its count
   is 16 or under, rising by 1 each time, else at once), else its count comes down by 1 to its low count */
void spark_stream_update(void *work)
{
    SprayEm *e = (SprayEm *)work;
    SprayInit *in = &e->init;
    Uint8 k;
    Sint32 skip;

    if ((stage_state_q.flags[6] & 4) != 0) {
        e->count = (Uint8)(e->count * 3);
        e->count = (Uint8)(e->count / 2);
        e->spread_b = (Uint8)(e->spread_b * 3);
        e->spread_b = (Uint8)(e->spread_b / 2);
    }
    e->frame = (Uint8)(e->frame + 1);
    if (e->frame < e->count) {
        e->n = e->n + 1;
        return;
    }
    if (e->mode == 0) {
        k = 0;
        skip = 0;
        for (;;) {
            in->speed[0] = rand_f() * 27.5f;
            if ((e->batch & 7) == 0) {
                in->speed[1] = ships_q[aim_player_index((Float *)in)]->pos[1];
            } else {
                in->speed[1] = rand_f() * 37.5f;
            }
            if (k > 32) {
                skip = 1;
                break;
            }
            k = k + 1;
            if (aim_beyond(625.0f, (Float *)in) != 0) {
                break;
            }
        }
        if (skip == 0) {
            spark_stream_part(in);
        }
    } else {
        if (e->mode == 1) {
            in->speed[0] = njSin(e->angle) * 27.5f;
            in->speed[1] = njCos(e->angle) * 37.5f;
            e->angle = e->angle + e->turn;
        }
        spark_stream_part(in);
    }
    e->batch = (Uint8)(e->batch + 1);
    if (e->n > e->limit) {
        if (e->mode != 0) {
            task_end(e);
            return;
        }
        if (e->count > 16) {
            task_end(e);
            return;
        }
        e->count = (Uint8)(e->count + 1);
    } else if (e->count > e->spread_b) {
        e->count = (Uint8)(e->count - 1);
    }
    e->frame = 0;
    e->n = e->n + 1;
}

/* 8C0C2A74: a part from the init record (part_a_make with 12 bytes of room): if made, its start (spark_stream_part_init);
   returns the part, or 0 */
PartA *spark_stream_part(SprayInit *init)
{
    PartA *p;

    p = part_a_make((Sint32 *)init, 12);
    if (p != 0) {
        spark_stream_part_init(p, init);
    }
    return p;
}

/* 8C0C29E0: a part's start: its flag 1 (not drawn, its motion stopped), its speed 0, its step spark_stream_part_step, its
   hit flag 4 cleared and its short at +0x2E 0; its room: the aim angle (aim_angle (2, its place)), set as its own angle too,
   the length 0 and the count 0; then the rising spark at its place, of the record's kind, size 1 */
void spark_stream_part_init(PartA *p, SprayInit *init)
{
    SprayPart *x;

    p->flags = p->flags | 1;
    p->p.vel.x = 0.0f;
    p->p.vel.y = 0.0f;
    p->p.vel.z = 0.0f;
    p->step = spark_stream_part_step;
    *(Uint16 *)((Uint8 *)p + 0x2E) = 0;
    p->p.hit.kind = p->p.hit.kind | 4;
    x = (SprayPart *)p->extra;
    x->angle = aim_angle(2, (Float *)&p->p.pos);
    p->p.rot_y = x->angle;
    x->len = 0.0f;
    x->count = 0;
    spark_rise_make(1.0f, init->kind, (Float *)&p->p.pos);
}

/* 8C0C28B4: a part's step: 0 waits (its count up; once it is past 31 its hit flag 1 is cleared, its angle is the aim angle
   of its place, its hit flag 4 cleared, its short at +0x2E set to 1, its count 0, and it goes on); 1 counts (on past 31 it
   goes on); 2 flies (its length up by 0.0125 to 0.65, then on) and its speed is polar_point of its length and angle; 3
   ends (returns 1) when it is culled. Each state moves its place by its speed (x and y) except the wait below 32 and the
   end. */
Sint32 spark_stream_part_step(void *work)
{
    PartA *p = (PartA *)work;
    SprayPart *x = (SprayPart *)p->extra;
    Uint16 old;

    switch (p->unk_68) {
    case 0:
        old = x->count;
        x->count = old + 1;
        if (old <= 31) {
            return 0;
        }
        p->flags = p->flags & 0xFE;
        x->angle = aim_angle(2, (Float *)&p->p.pos);
        p->p.rot_y = x->angle;
        p->p.hit.kind = p->p.hit.kind & 0xFFFB;
        *(Uint16 *)((Uint8 *)p + 0x2E) = 1;
        x->count = 0;
        p->unk_68 = p->unk_68 + 1;
        break;
    case 1:
        old = x->count;
        x->count = old + 1;
        if (old > 31) {
            p->unk_68 = p->unk_68 + 1;
        }
        break;
    case 2:
        if (x->len < 0.65f) {
            x->len = x->len + 0.0125f;
        } else {
            p->unk_68 = p->unk_68 + 1;
        }
        njPushMatrixEx();
        polar_point(x->len, x->angle, &p->p.vel);
        njPopMatrixEx();
        break;
    case 3:
        if (p->p.culled != 0) {
            return 1;
        }
        break;
    default:
        break;
    }
    p->p.pos.x = p->p.pos.x + p->p.vel.x;
    p->p.pos.y = p->p.pos.y + p->p.vel.y;
    return 0;
}
