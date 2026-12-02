/* ring11_burst.c: a ring of eleven shots and its burst (ring11_burst.h): the ring round an owner's point (ring_shot_make),
   a burst timer with the owner's record, which makes its piece after 60 frames, and a piece's burst when it ends. */
#include "sdk.h"
#include "task.h"
#include "bullet.h"
#include "collide.h"
#include "obj_draw.h"
#include "spray.h"
#include "script.h"
#include "ring_shot.h"
#include "ring11_burst.h"

extern Sint32 FUN_8c0c4d6c(Uint8 *record);     /* 8C0C4D6C: makes a burst's piece from the record (not yet written) */

/* 8C0C4394: a burst timer's update: while the stage is short of 13500 its frame count goes up, and at 60 its piece is made
   from the record (FUN_8c0c4d6c) and the timer ends; past 13500 it ends at once */
void burst_timer_update(void *work)
{
    BurstTimer *b = work;
    Sint16 f;

    if (stage_state_q.pos <= 13500.0f) {
        f = b->frame;
        b->frame = f + 1;
        if ((Sint16)(f + 1) == 60) {
            FUN_8c0c4d6c(b->record);
            task_end(b);
        }
    } else {
        task_end(b);
    }
}

/* 8C0C43E0: makes a burst timer (task burst_timer_update, no draw, work 0x44, list 3): its frame count 0, its record
   copied from the given 0x40 bytes, and the record's team byte (+0x39) flipped. Returns it, or 0 */
void burst_timer_make(Uint8 *src)
{
    BurstTimer *b = task_create(burst_timer_update, 0, 0x44, 3);

    if (b != 0) {
        Sint32 k;

        b->frame = 0;
        for (k = 0; k < 0x40; k++) {
            b->record[k] = src[k];
        }
        b->record[0x39] = b->record[0x39] ^ 1;
    }
}

/* 8C0C42C4: a burst piece's draw: its model in the place (x, y, and z less the camera's distance) with its angles, its
   visible byte (the model's result, with its motion); a piece not visible (and its motion running) goes in list 3's hit
   list */
void burst_piece_draw(void *work)
{
    Uint8 *w = work;

    njPushMatrixEx();
    njTranslate(0, *(Float *)(w + 4), *(Float *)(w + 8), *(Float *)(w + 0xC) - (Float)DAT_8c1e7e90->dist);
    njRotateX(0, 0x4000);
    njRotateY(0, *(Sint32 *)(w + 0x20));
    njRotateZ(0, *(Sint32 *)(w + 0x24));
    njPushMatrixEx();
    w[0] = (Uint8)obj_model_draw_motion(*(Float *)(w + 0x70), 0x8000001, 0x20000, (DrawObj *)(w + 0x28), w[0x6D]);
    njPopMatrixEx();
    if (w[0x6A] != 0 && w[0] == 0) {
        hit_list_add(3, (HitObj *)(w + 0x28));
    }
    njPopMatrixEx();
}

/* 8C0C44F0: a piece's burst at pos (and its velocity vel): n bullets (21 in a ring, with the speed f), a spray of pieces
   (piece_burst: the spread f * 2.5 + 2, reach 0.75, speed 0.25) and the object's chain (its colour from the object's
   byte 2, its side from byte 3's flag 8) */
void piece_end_burst(Sint32 unused, Uint8 *obj, NJS_POINT3 *pos, NJS_POINT3 *vel, Uint32 n, Float f)
{
    bullet_burst_b(pos, vel, 21, f, f);
    piece_burst(f * 2.5f + 2.0f, obj, pos, n, 0.75f, 0.25f);
    chain_add((obj[3] & 8) != 0, obj[2] & 3, pos);
}

/* 8C0C4460: makes a ring of eleven shots round the owner's point (its x at +4 times 0.95, its y at +8 less 3.5, z 0): each
   shot at an angle 0x1745 (about a turn in eleven) on from the last (ring_shot_make), then the burst timer with the
   owner's record at +0xC4 (burst_timer_make) */
void ring11_make(Uint8 *owner)
{
    NJS_POINT3 centre;
    Sint32 angle = 0;
    Uint8 n = 0;

    centre.x = *(Float *)(owner + 4) * 0.95f;
    centre.y = *(Float *)(owner + 8) - 3.5f;
    centre.z = 0.0f;
    do {
        ring_shot_make((Sint32 *)&centre, angle);
        n = n + 1;
        angle = angle + 0x1745;
    } while (n < 11);
    burst_timer_make(owner + 0xC4);
}
