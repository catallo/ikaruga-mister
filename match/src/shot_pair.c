/* shot_pair.c: a pair of shots that rise: each is a hit box (its place, two points by box_init) that moves up by
   DAT_8c200df4 a frame and is probed by the stage's areas (area_add); the pair is drawn as a model (kind 1 to 4) at its
   height, 20 above the pair's, in front of the camera. Made from a ShotSrc; shot_pair_limit_* stop at stage position
   420 (the stage's end). */
#include "sdk.h"
#include "task.h"
#include "camera.h"
#include "model.h"
#include "area.h"
#include "shot_pair.h"

extern Float DAT_8c200df4;              /* 8C200DF4: the frame's time (not named yet) */
extern Uint32 DAT_8c0ee858[4];          /* 8C0EE858: the four models of the kinds 1 to 4 */
extern Float DAT_8c0ee868[];            /* 8C0EE868: the first shot's box points (4 points) */
extern Float DAT_8c0ee888[];            /* 8C0EE888: the second shot's box points */
extern Float stage_pos;                 /* 8C1E7D64: the stage's position */

/* 8C0AE520: the pair's draw: if its kind is not 0, its model (kind - 1 of the four) at (0, y1 + 20, -dist) from the
   camera, turned a quarter about X; the model is drawn with flags 0 */
void shot_pair_draw(void *work)
{
    ShotPair *s = work;
    Uint32 tbl[4];

    if (s->kind != 0) {
        tbl[0] = DAT_8c0ee858[0];
        tbl[1] = DAT_8c0ee858[1];
        tbl[2] = DAT_8c0ee858[2];
        tbl[3] = DAT_8c0ee858[3];
        njPushMatrixEx();
        njTranslate(0, 0.0f, s->y1 + 20.0f, 0.0f - (Float)DAT_8c1e7e90->dist);
        njRotateX(0, 0x4000);
        model_draw(0, tbl[s->kind - 1]);
        njPopMatrixEx();
    }
}

/* 8C0AE5BC: the pair's step: while its height is not below -80, both heights go up by DAT_8c200df4 and both shots are
   probed by the areas; below -80 the task ends */
void shot_pair_step(void *work)
{
    ShotPair *s = work;

    if (s->y1 >= -80.0f) {
        s->y1 = s->y1 + DAT_8c200df4;
        s->y2 = s->y2 + DAT_8c200df4;
        area_add((Float *)&s->x1, (Area *)&s->box1);
        area_add((Float *)&s->x2, (Area *)&s->box2);
    } else {
        task_end(work);
    }
}

/* 8C0AE61C: makes a pair with the update given (task list 1, the pair's draw, 0x4C bytes) from src: its kind, the two
   x's (a, b), both heights at src's y, its two boxes (box_init, 4 points each). Returns nothing (the game leaves box_init's value in r0) */
void shot_pair_spawn(void (*update)(void *), ShotSrc *src)
{
    ShotPair *s = task_create(update, shot_pair_draw, 0x4C, 1);

    if (s != 0) {
        s->kind = src->kind;
        s->x1 = src->a;
        s->y1 = src->y;
        s->unk_0c = 0;
        s->x2 = src->b;
        s->y2 = src->y;
        s->unk_18 = 0;
        box_init(&s->box1, DAT_8c0ee868, 4);
        box_init(&s->box2, DAT_8c0ee888, 4);
    }
}

/* 8C0AE6A8: makes a pair that steps with shot_pair_step (shot_pair_spawn) */
void shot_pair_make(ShotSrc *src)
{
    shot_pair_spawn(shot_pair_step, src);
}

/* 8C0AE6BC: the pair's step while the stage is on: past stage position 420 the pair ends, else shot_pair_step */
void shot_pair_limit_step(void *work)
{
    if (stage_pos > 420.0f) {
        task_end(work);
    } else {
        shot_pair_step(work);
    }
}

/* 8C0AE6F4: makes a pair that stops with the stage (shot_pair_limit_step, shot_pair_spawn) */
void shot_pair_limit_make(ShotSrc *src)
{
    shot_pair_spawn(shot_pair_limit_step, src);
}

/* 8C0AE708: fires a pair: its record from the place vec (x, y, z), the two x's a and b, its kind; then shot_pair_make */
void shot_pair_fire(Sint32 kind, Float *vec, Float a, Float b)
{
    ShotSrc s;

    s.x = vec[0];
    s.y = vec[1];
    s.z = vec[2];
    s.unk_0c = 0;
    s.unk_10 = 0;
    s.unk_14 = 0;
    s.a = a;
    s.b = b;
    s.unk_20[0] = 0.0f;
    s.unk_20[1] = 0.0f;
    s.unk_20[2] = 0.0f;
    s.unk_20[3] = 0.0f;
    s.unk_20[4] = 0.0f;
    s.unk_20[5] = 0.0f;
    s.kind = kind;
    s.unk_39[0] = 0;
    s.unk_39[1] = 0;
    s.unk_39[2] = 0;
    s.unk_39[3] = 0;
    s.unk_39[4] = 0;
    s.unk_39[5] = 0;
    s.unk_39[6] = 0;
    shot_pair_make(&s);
}
