/* puff_fx.c: the puffs (match/include/puff_fx.h). The grow kind (8C09CCAC, 8C09CC34, 8C09CCF0) lives for its life
   (0xFF down by 20 a frame), its scale growing by 0.1 a frame; the shrink kind (8C09CDF4, 8C09CD7C, 8C09CE18) lives
   for the life it is made with, down by 5 a frame, at a fixed scale of 0.35. Both are drawn at their place in front
   of the camera. */
#include "sdk.h"
#include "task.h"
#include "sprite.h"
#include "camera.h"
#include "puff_fx.h"

/* 8C09CCAC: a grow puff's update: while its life is over 20 it goes on (down 20), its scale up by 0.1; else it ends */
void puff_grow_update(void *work)
{
    Puff *p = work;

    if (p->life > 20) {
        p->life = p->life - 20;
        p->scale.x = p->scale.x + 0.1f;
        p->scale.y = p->scale.x;
    } else {
        task_end(p);
    }
}

/* 8C09CC34: a grow puff's draw: its sprite (0x10903) at its place, its colour its life */
void puff_grow_draw(void *work)
{
    Puff *p = work;

    njPushMatrixEx();
    njTranslate(0, p->pos.x, p->pos.y, p->pos.z - (Float)DAT_8c1e7e90->dist);
    ((Uint8 *)&draw_color_a)[3] = p->life;
    sprite_draw_here_nearer(1.0f, p->flags, 0x10903, &p->scale, 0);
    njPopMatrixEx();
}

/* 8C09CCF0: makes a grow puff (list 4, work 0x1C) at pos: life 0xFF, scale 0.25; alt 0 takes bank 0x87, else 0x84 */
void puff_grow_create(Uint8 alt, NJS_POINT3 *pos)
{
    Puff *p;

    p = task_create(puff_grow_update, puff_grow_draw, 0x1C, 4);
    if (p != 0) {
        p->pos = *pos;
        p->life = 0xFF;
        p->flags = 0x21000002;
        if (alt == 0) {
            p->flags = p->flags | 0x870000;
        } else {
            p->flags = p->flags | 0x840000;
        }
        p->scale.x = 0.25f;
        p->scale.y = 0.25f;
    }
}

/* 8C09CDF4: a shrink puff's update: its life down by 5; it ends at 0 */
void puff_shrink_update(void *work)
{
    Puff *p = work;

    p->life = p->life - 5;
    if (p->life == 0) {
        task_end(p);
    }
}

/* 8C09CD7C: a shrink puff's draw: its sprite (0x10A02) at its place, its colour its life */
void puff_shrink_draw(void *work)
{
    Puff *p = work;

    njPushMatrixEx();
    njTranslate(0, p->pos.x, p->pos.y, p->pos.z - (Float)DAT_8c1e7e90->dist);
    ((Uint8 *)&draw_color_a)[3] = p->life;
    sprite_draw_here_nearer(1.0f, p->flags, 0x10A02, &p->scale, 0);
    njPopMatrixEx();
}

/* 8C09CE18: makes a shrink puff (list 4, work 0x1C) at pos: life as given, scale 0.35; alt as puff_grow_create */
void puff_shrink_create(Uint8 alt, Uint8 life, NJS_POINT3 *pos)
{
    Puff *p;

    p = task_create(puff_shrink_update, puff_shrink_draw, 0x1C, 4);
    if (p != 0) {
        p->pos = *pos;
        p->life = life;
        p->flags = 0x21000002;
        if (alt == 0) {
            p->flags = p->flags | 0x870000;
        } else {
            p->flags = p->flags | 0x840000;
        }
        p->scale.x = 0.35f;
        p->scale.y = 0.35f;
    }
}
