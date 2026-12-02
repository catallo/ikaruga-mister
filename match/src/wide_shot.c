/* wide_shot.c: a wide shot: a model drawn at a place in front of the camera, and two boxes at x -26 and +26 (-12.5 and
   +12.5 for kind 4) that rise by DAT_8c200df4 a frame and are probed by the areas while the boxes are on (kinds 0, 1,
   2 and 4). The shot ends when its height is below -142.5. */
#include "sdk.h"
#include "task.h"
#include "camera.h"
#include "model.h"
#include "area.h"
#include "wide_shot.h"

extern Float DAT_8c200df4;              /* 8C200DF4: the frame's time (not named yet) */
extern Float DAT_8c0ee998[];            /* 8C0EE998: the first box's points */
extern Float DAT_8c0ee9b8[];            /* 8C0EE9B8: the second box's points */

/* 8C0AE900: the shot's draw: its model (flags 0x40000000) at (x, y, z - dist) from the camera, turned a quarter about X */
void wide_shot_draw(void *work)
{
    WideShot *w = work;

    njPushMatrixEx();
    njTranslate(0, w->x, w->y, w->z - (Float)DAT_8c1e7e90->dist);
    njRotateX(0, 0x4000);
    model_draw(0x40000000, w->model);
    njPopMatrixEx();
}

/* 8C0AE970: the shot's step: below -142.5 it ends; else its height goes up by DAT_8c200df4 (both boxes too) and, with
   its boxes on, both boxes are probed by the areas */
void wide_shot_step(void *work)
{
    WideShot *w = work;

    if (w->y < -142.5f) {
        task_end(work);
        return;
    }
    w->y = w->y + DAT_8c200df4;
    w->y1 = w->y1 + DAT_8c200df4;
    w->y2 = w->y2 + DAT_8c200df4;
    if (w->boxes != 0) {
        area_add((Float *)&w->x1, (Area *)&w->box1);
        area_add((Float *)&w->x2, (Area *)&w->box2);
    }
}

/* 8C0AE9E4: makes a wide shot (wide_shot_step, wide_shot_draw, 0x5C bytes, list 1) from src: its height a + 40, its
   boxes at a, its model by the kind (0: 0x90000, 1: 0x90001, 2: 0x90002, 3: 0x90006, 4: 0x90007, 5: 0x90008). Its two
   boxes are made (box_init, 4 points) when the kind has them (0, 1, 2 and 4) */
void wide_shot_make(WideSrc *src)
{
    WideShot *w = task_create(wide_shot_step, wide_shot_draw, 0x5C, 1);

    if (w != 0) {
        w->x = 0.0f;
        w->y = src->a + 40.0f;
        w->z = 0.0f;
        if (src->kind == 4) {
            w->x1 = -12.5f;
            w->x2 = 12.5f;
        } else {
            w->x1 = -26.0f;
            w->x2 = 26.0f;
        }
        w->y1 = src->a;
        w->y2 = src->a;
        w->unk_1c = 0.0f;
        w->unk_28 = 0.0f;
        w->boxes = 0;
        switch (src->kind) {
        case 0:
            w->boxes = 1;
            w->model = 0x90000;
            break;
        case 1:
            w->boxes = 1;
            w->model = 0x90001;
            break;
        case 2:
            w->boxes = 1;
            w->model = 0x90002;
            break;
        case 3:
            w->model = 0x90006;
            break;
        case 4:
            w->boxes = 1;
            w->model = 0x90007;
            break;
        case 5:
            w->model = 0x90008;
            break;
        }
        if (w->boxes != 0) {
            box_init(&w->box1, DAT_8c0ee998, 4);
            box_init(&w->box2, DAT_8c0ee9b8, 4);
        }
    }
}

/* 8C0AEB48: fires a wide shot of kind at height a: its record (all 0 but a and kind), then wide_shot_make */
void wide_shot_fire(Sint32 kind, Float a)
{
    WideSrc s;

    s.unk_00 = 0;
    s.a = a;
    s.unk_08 = 0;
    s.unk_14 = 0;
    s.unk_10 = 0;
    s.unk_0c = 0;
    s.unk_18[7] = 0.0f;
    s.unk_18[6] = 0.0f;
    s.unk_18[5] = 0.0f;
    s.unk_18[4] = 0.0f;
    s.unk_18[3] = 0.0f;
    s.unk_18[2] = 0.0f;
    s.unk_18[1] = 0.0f;
    s.unk_18[0] = 0.0f;
    s.kind = kind;
    s.unk_39[6] = 0;
    s.unk_39[5] = 0;
    s.unk_39[4] = 0;
    s.unk_39[3] = 0;
    s.unk_39[2] = 0;
    s.unk_39[1] = 0;
    s.unk_39[0] = 0;
    wide_shot_make(&s);
}
