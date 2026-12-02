/* spark_seq.c: the spark sequence and the big object it sparks from. spark_seq_update (a task, list 3, work 0x10):
   once watch slot 1 is empty it counts 16 frames, then throws out twelve sparks in two rows of six (spark_side_make,
   the second row with the kind's other bit, and a second group with the kind and side flag turned round) and ends;
   until then its height falls 0.1 a frame and its frame count runs to its limit. spark_flash_draw is the flash of a
   spark object: two sprites at two places with random sizes. spark_obj_draw draws the object: its model, its flash
   while it lives, its hit object in list 3 and a beam of four sprites while its length is over 0. */
#include "sdk.h"
#include "task.h"
#include "watch.h"
#include "sprite.h"
#include "game.h"
#include "camera.h"
#include "collide.h"
#include "obj_draw.h"
#include "spark_part.h"
#include "spark_seq.h"

extern Float rand_f(void);                      /* 8C07954C: -1 to 1 */
extern NJS_VECTOR DAT_8c0e8760[2];              /* 8C0E8760: the flash's two places (12 bytes each) */

/* 8C0A9160: the sequence's update (see the file's note) */
void spark_seq_update(void *work)
{
    SparkSeq *s = work;
    Uint16 t;
    Uint8 kind;
    Uint8 f;

    if (s->frame > s->limit) {
        task_end(s);
        return;
    }
    if (s->state == 0) {
        if (watch_count(1) == 0) {
            s->timer = 0;
            s->state = s->state + 1;
        }
    } else if (s->state == 1) {
        t = s->timer;
        s->timer = t + 1;
        if (t > 15) {
            kind = s->kind;
            f = s->flags & 1;
            if ((s->flags & 0x80) != 0) {
                s->y = s->y + 7.5f;
            }
            spark_side_make(kind, f, s->y + 5.0f);
            spark_side_make(kind | 2, f, s->y + 2.0f);
            spark_side_make(kind, f, s->y - 3.0f);
            spark_side_make(kind | 2, f, s->y - 6.0f);
            spark_side_make(kind, f, s->y - 11.0f);
            spark_side_make(kind | 2, f, s->y - 14.0f);
            kind = kind ^ 1;
            if ((s->flags & 0x40) == 0) {
                f = f ^ 1;
            }
            spark_side_make(kind, f, s->y + 5.0f);
            spark_side_make(kind | 2, f, s->y + 2.0f);
            spark_side_make(kind, f, s->y - 3.0f);
            spark_side_make(kind | 2, f, s->y - 6.0f);
            spark_side_make(kind, f, s->y - 11.0f);
            spark_side_make(kind | 2, f, s->y - 14.0f);
            task_end(s);
            return;
        }
    }
    s->y = s->y - 0.1f;
    s->frame = s->frame + 1;
}

/* 8C0A9354: makes a sequence (task_create, update 8C0A9160, work 0x10, list 3) at height y, with its frame limit,
   flags and kind; its state 0 and frame 0 */
void spark_seq_make(Float y, Uint16 limit, Uint8 flags, Uint8 kind)
{
    SparkSeq *s = task_create(spark_seq_update, 0, 0x10, 3);

    if (s != 0) {
        s->state = 0;
        s->frame = 0;
        s->limit = limit;
        s->flags = flags;
        s->kind = kind;
        s->y = y;
    }
}

/* 8C0A93A4: a stage event's routine (record 83 of the stage 2 table at 8C0EA69C, due at once): a spark sequence at
   height 37.5 with frame limit 300, flags 65 and kind 0 (spark_seq_make, as a tail call) */
void spark_seq_event_make(void)
{
    spark_seq_make(37.5f, 300, 65, 0);
}

/* 8C0A93C0: the flash of a spark object: two sprites at each of two places (DAT_8c0e8760), each with a random size
   (a near one and a far one), the first in a colour from the frame's parity and the second in draw_color_a with its
   top byte 0x78; the flash's colour bit comes from `which` (bit 0) */
void spark_flash_draw(Uint8 which)
{
    NJS_POINT2 sa;
    NJS_POINT2 sb;
    Float r;
    Uint32 bits;
    Uint32 id;
    Sint32 i;

    r = rand_f();
    sa.x = (r * 0.125f + 1.125f) * 0.125f;
    sa.y = sa.x;
    r = rand_f();
    sb.x = (r * 0.125f + 2.0f) * 0.125f;
    sb.y = sb.x;
    if ((which & 1) == 0) {
        bits = 0x840000;
    } else {
        bits = 0x870000;
    }
    if ((g_frame_run & 1) == 0) {
        id = 0x10A03;
    } else {
        id = 0x10A02;
    }
    for (i = 0; i < 2; i++) {
        njPushMatrixEx();
        njTranslateEx(&DAT_8c0e8760[i]);
        sprite_draw_3d(bits | 0x1000102, id, &sa, 0);
        njTranslate(0, 0.0f, -0.05f, 2.75f);
        *((Uint8 *)&draw_color_a + 3) = 0x78;
        sprite_draw_3d(bits | 0x20000102, 0x10A02, &sb, 0);
        njPopMatrixEx();
    }
}

/* 8C0A9540: a spark object's draw: its matrix pushed, placed at its place (z less the camera's distance), turned
   about X by 90 degrees, about Y and Z; its model drawn by its nodes at its frame (its result in +0); its flash and
   its hit object (list 3) while it lives; then the beam: while its length is over 0, four sprites at its four places,
   each at its angle (0x4000 apart), its scale the length */
void spark_obj_draw(void *work)
{
    SparkObj *o = work;
    NJS_POINT2 scale;
    Uint32 bits;
    Sint32 ang;
    Sint32 i;

    njPushMatrixEx();
    njTranslate(0, o->pos.x, o->pos.y, o->pos.z - (Float)DAT_8c1e7e90->dist);
    njRotateX(0, 0x4000);
    njRotateY(0, o->rot_y);
    njRotateZ(0, o->rot_z);
    o->done = obj_model_draw_nodes_motion(o->frame, 0x8000001, 0x30000, (DrawObj *)&o->unk_28, o->nodes, o, 2);
    if (o->done == 0) {
        spark_flash_draw(o->kind);
    }
    if (o->done == 0) {
        hit_list_add(3, (HitObj *)&o->unk_28);
    }
    njPopMatrixEx();
    if ((o->kind & 1) == 0) {
        bits = 0x840000;
    } else {
        bits = 0x800000;
    }
    bits = bits | 2;
    if (o->length > 0.0f) {
        ang = o->angle;
        scale.x = o->length;
        scale.y = o->length;
        for (i = 0; i < 4; i++) {
            njPushMatrixEx();
            njTranslate(0, o->arm[i].x, o->arm[i].y, o->arm[i].z - (Float)DAT_8c1e7e90->dist);
            sprite_draw_here_nearer(5.0f, bits, 0x10608, &scale, ang);
            njPopMatrixEx();
            ang = ang + 0x4000;
        }
    }
}
