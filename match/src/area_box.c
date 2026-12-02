/* area_box.c: a box that rises and is probed by the stage's areas: it goes up by DAT_8c200df4 a frame, and is probed
   (area_add) while it is above -40 less its box's top; it ends when the stage passes 420 or it is below -80. */
#include "sdk.h"
#include "task.h"
#include "area.h"
#include "area_box.h"

extern Float DAT_8c200df4;              /* 8C200DF4: the frame's time (not named yet) */
extern Float DAT_8c0ee8a8[];            /* 8C0EE8A8: the box points of the kinds 0 to 5 */
extern Float DAT_8c0ee8d8[];
extern Float DAT_8c0ee908[];
extern Float DAT_8c0ee928[];
extern Float DAT_8c0ee948[];
extern Float DAT_8c0ee970[];
extern Float stage_pos;                 /* 8C1E7D64: the stage's position */

/* 8C0AE7AC: the box's step: past stage position 420 it ends; while its height is not below -80 it goes up by DAT_8c200df4,
   and when it is above -40 less its box's top it is probed (area_add) at its place; below -80 it ends */
void area_box_step(void *work)
{
    AreaBox *b = work;

    if (stage_pos > 420.0f) {
        task_end(work);
        return;
    }
    if (-80.0f > b->y) {
        task_end(work);
        return;
    }
    b->y = b->y + DAT_8c200df4;
    if (b->y > -40.0f - b->box.maxy) {
        area_add((Float *)&b->x, (Area *)&b->box);
    }
}

/* 8C0AE824: makes a box (area_box_step, 0x24 bytes, list 1) at src's height, its points by the kind (0: 6 points, 1: 6,
   2: 4, 3: 4, 4: 5, 5: 5). Nothing for another kind */
void area_box_make(AreaBoxSrc *src)
{
    AreaBox *b = task_create(area_box_step, 0, 0x24, 1);

    if (b != 0) {
        b->x = 0.0f;
        b->y = src->y;
        b->unk_08 = 0;
        switch (src->kind) {
        case 0:
            box_init(&b->box, DAT_8c0ee8a8, 6);
            break;
        case 1:
            box_init(&b->box, DAT_8c0ee8d8, 6);
            break;
        case 2:
            box_init(&b->box, DAT_8c0ee908, 4);
            break;
        case 3:
            box_init(&b->box, DAT_8c0ee928, 4);
            break;
        case 4:
            box_init(&b->box, DAT_8c0ee948, 5);
            break;
        case 5:
            box_init(&b->box, DAT_8c0ee970, 5);
            break;
        }
    }
}
