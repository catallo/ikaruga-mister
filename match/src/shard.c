/* shard.c: a shard, a piece of model thrown out (shard_create, task shard_update and draw shard_draw, list 4):
   it flies by its speed and turns about z by its speed, and draws its model's motion; it ends when it is above
   the ground and its motion has ended */
#include "sdk.h"
#include "task.h"
#include "camera.h"
#include "model.h"
#include "motion.h"
#include "shard.h"
#include "game.h"

/* 8C0953CC: a shard's update: it flies on while it is hit, or on the ground, or its motion has not ended; else it
   ends. It moves by its speed and turns by -vx * 16384, and its motion steps by 1 */
void shard_update(void *work)
{
    Shard *s = work;

    if (U8(s->hit) == 0 && s->pos.y > 0.0f && U8(s->done) != 0) {
        task_end(s);
        return;
    }
    s->pos.x = s->pos.x + s->vx;
    s->pos.y = s->pos.y + s->vy;
    s->angle = (Sint32)(-s->vx * 16384.0f);
    motion_step(s->mflags, 0x30000, s->motion, &s->frame, 1.0f);
}

/* 8C095310: a shard's draw: its model at its place, turned about x and y and by its angle about z; the model's
   motion at its frame is drawn, and its result is kept in done. The model is drawn the other way when side is set */
void shard_draw(void *work)
{
    Shard *s = work;
    Uint32 flags = 0x48000000;

    if (U8(s->side) != 0) {
        flags = 0x48010000;
    }
    njPushMatrixEx();
    njTranslate(0, s->pos.x, s->pos.y, s->pos.z - (Float)DAT_8c1e7e90->dist);
    njRotateX(0, 0xFFFFC000);
    njRotateY(0, 0x8000);
    njRotateZ(0, s->angle);
    s->done = model_draw_motion(s->frame, flags, 0x30000, s->motion);
    njPopMatrixEx();
}

/* 8C095454: makes a shard (task shard_update, shard_draw, work 0x28, list 4) at the record's place, with its
   speed and side; it starts at the turn 0, the frame 0 and the first motion */
Shard *shard_create(ShardRec *rec)
{
    Shard *s;

    s = task_create(shard_update, shard_draw, 0x28, 4);
    if (s != 0) {
        s->pos.x = rec->pos.x;
        s->pos.y = rec->pos.y;
        s->pos.z = rec->pos.z;
        s->done = 0;
        s->side = rec->side;
        s->unk_08 = 0;
        s->hit = 0;
        s->motion = 0;
        s->mflags = 0;
        s->frame = 0.0f;
        s->angle = 0;
        s->vx = rec->vx;
        s->vy = rec->vy;
    }
    return s;
}
