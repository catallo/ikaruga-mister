/* burst_fx.c: the halos and puffs of a burst. A halo (halo_create) is a sprite that grows by 0.1 a frame and fades
   by 20 a frame; a puff (puff_create) is a sprite that fades by 8 a frame. Each draws at its place, in front of the
   camera's distance. */
#include "sdk.h"
#include "task.h"
#include "sprite.h"
#include "camera.h"
#include "burst_fx.h"

/* 8C091814: a halo's update: its alpha down by 20 a frame, its size (both) up by 0.1; it ends at 20 or less */
void halo_update(void *work)
{
    Halo *h = work;

    if (h->alpha > 20) {
        h->alpha = h->alpha - 20;
        h->scale[0] = h->scale[0] + 0.1f;
        h->scale[1] = h->scale[0];
    } else {
        task_end(h);
    }
}

/* 8C09179C: a halo's draw: its place (in front of the camera's distance), its alpha, its sprite (0x10903) */
void halo_draw(void *work)
{
    Halo *h = work;

    njPushMatrixEx();
    njTranslate(0, h->pos.x, h->pos.y, h->pos.z - (Float)DAT_8c1e7e90->dist);
    ((Uint8 *)&draw_color_a)[3] = h->alpha;
    sprite_draw_here_nearer(1.0f, h->flags, 0x10903, (NJS_POINT2 *)h->scale, 0);
    njPopMatrixEx();
}

/* 8C091858: makes a halo at pos (task halo_update, draw halo_draw, work 0x1C, list 4): alt 0 is the 0x870000 flags,
   else 0x840000; alpha 0xFF; size 0.25 */
void halo_create(Uint8 alt, NJS_POINT3 *pos)
{
    Halo *h;

    h = task_create(halo_update, halo_draw, 0x1C, 4);
    if (h != 0) {
        h->pos = *pos;
        h->alpha = 0xFF;
        h->flags = 0x21000002;
        if (alt == 0) {
            h->flags = h->flags | 0x870000;
        } else {
            h->flags = h->flags | 0x840000;
        }
        h->scale[1] = 0.25f;
        h->scale[0] = 0.25f;
    }
}

/* 8C091950: a puff's update: its alpha down by 8 a frame; it ends at 8 or less */
void puff_update(void *work)
{
    Puff *p = work;

    if (p->alpha > 8) {
        p->alpha = p->alpha - 8;
    } else {
        task_end(p);
    }
}

/* 8C0918E4: a puff's draw: its place (in front of the camera's distance), its alpha, its sprite (flags, id) */
void puff_draw(void *work)
{
    Puff *p = work;

    njPushMatrixEx();
    njTranslate(0, p->pos.x, p->pos.y, p->pos.z - (Float)DAT_8c1e7e90->dist);
    ((Uint8 *)&draw_color_a)[3] = p->alpha;
    sprite_draw_here_nearer(1.0f, p->flags, p->id, (NJS_POINT2 *)p->scale, 0);
    njPopMatrixEx();
}

/* 8C091978: makes a puff at pos (task puff_update, draw puff_draw, work 0x20, list 4): life; alt 0 is the 0x8D0000
   flags and sprite 0x10904, else 0x810000 and 0x10A03; size 0.45 */
void puff_create(Uint8 alt, Uint8 life, NJS_POINT3 *pos)
{
    Puff *p;

    p = task_create(puff_update, puff_draw, 0x20, 4);
    if (p != 0) {
        p->pos = *pos;
        p->alpha = life;
        p->flags = 0x21000002;
        if (alt == 0) {
            p->flags = p->flags | 0x8D0000;
            p->id = 0x10904;
        } else {
            p->flags = p->flags | 0x810000;
            p->id = 0x10A03;
        }
        p->scale[1] = 0.45f;
        p->scale[0] = 0.45f;
    }
}
