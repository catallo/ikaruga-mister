/* wipe_fx.c: a screen wipe: a bar across the screen that rises from the bottom (wipe_update, wipe_draw), and the
   marks that light up when the object they watch is flagged (wipe_mark_*). */
#include "sdk.h"
#include "task.h"
#include "sprite.h"
#include "sprite2d.h"
#include "wipe_fx.h"

/* 8C08CE08: a mark for holder (task wipe_mark_update, list 4, work 0xC) */
void wipe_mark_create(void *holder, Uint32 id)
{
    WipeMark *m;

    m = task_create(wipe_mark_update, wipe_mark_draw, 0xC, 4);
    if (m != 0) {
        m->holder = holder;
        m->state = 0;
        m->alpha = 0;
        m->id = id;
    }
}

/* 8C08CDA0: the mark's update: alpha up 5 to 200, then it waits until the holder's flag (+2) is set, then it
   fades (alpha down 5; it ends below 6) */
void wipe_mark_update(void *work)
{
    WipeMark *m = work;

    if (m->state == 0) {
        if (m->alpha < 200) {
            m->alpha += 5;
        } else {
            m->state = 1;
        }
    } else if (m->state == 1) {
        if (*((Uint8 *)m->holder + 2) != 0) {
            m->state = 2;
        }
    } else if (m->state == 2) {
        if (m->alpha < 6) {
            task_end(m);
        } else {
            m->alpha -= 5;
        }
    }
}

/* 8C08CD68: the mark's draw: its alpha is the colour's alpha (draw_color_b), its sprite at the holder's place */
void wipe_mark_draw(void *work)
{
    WipeMark *m = work;

    draw_color_b = ((Uint32)m->alpha << 24) | 0xFFFFFF;
    sprite_draw_pos(0x11000000, m->id, (SpritePos *)((Uint8 *)m->holder + 0x50), 0);
}

/* 8C08CE44: the bar's draw: its four corners as a polygon (blend 0) */
void wipe_draw(void *work)
{
    Wipe *w = work;

    draw_blend(0);
    njDrawPolygon2DExStart(1);
    njDrawPolygon2DExSetData((NJS_POLYGON_VTX *)&w->vtx[0], 4);
    njDrawPolygon2DExEnd();
}

/* 8C08CE7C: the wipe's update: rises (height up 5, alpha up 5 to 200), waits 0xB5 frames, then falls (alpha down
   5; it ends below 6). Its marks come at frames 0x20, 0x28, 0x30 and 0x38 (id, id+1 ...). Its corners' colour is
   its alpha, and its top corners follow the height */
void wipe_update(void *work)
{
    Wipe *w = work;
    Uint16 n;

    if (w->state == 0) {
        w->height += 5.0f;
        if (w->alpha < 200) {
            w->alpha += 5;
        } else {
            w->state++;
            w->counter = 0;
        }
    } else if (w->state == 1) {
        n = w->counter;
        w->counter = n + 1;
        if (n > 0xB4) {
            w->flag = 1;
            w->state++;
        }
    } else if (w->state == 2) {
        if (w->alpha < 6) {
            task_end(w);
        } else {
            w->alpha -= 5;
        }
    }
    if (w->stage == 0x20) {
        wipe_mark_create(w, w->id);
    } else if (w->stage == 0x28) {
        wipe_mark_create(w, w->id + 1);
    } else if (w->stage == 0x30) {
        wipe_mark_create(w, w->id + 2);
    } else if (w->stage == 0x38) {
        wipe_mark_create(w, w->id + 3);
    }
    w->vtx[2].y = w->height;
    w->vtx[3].y = w->height;
    w->vtx[0].colour = (Uint32)w->alpha << 24;
    w->vtx[1].colour = (Uint32)w->alpha << 24;
    w->vtx[2].colour = (Uint32)w->alpha << 24;
    w->vtx[3].colour = (Uint32)w->alpha << 24;
    w->stage++;
}

/* 8C08CFA0: a wipe (task wipe_update, draw wipe_draw, list 4, work 0x5C) for the id given */
void wipe_create(Uint32 id)
{
    Wipe *w;

    w = task_create(wipe_update, wipe_draw, 0x5C, 4);
    if (w != 0) {
        w->state = 0;
        w->alpha = 0;
        w->flag = 0;
        w->stage = 0;
        w->id = id;
        w->height = 0.0f;
        w->vtx[0].x = 640.0f;  w->vtx[0].y = 0.0f;  w->vtx[0].z = 1.0010000467300415f;  w->vtx[0].colour = 0;
        w->vtx[1].x = 0.0f;    w->vtx[1].y = 0.0f;  w->vtx[1].z = 1.0010000467300415f;  w->vtx[1].colour = 0;
        w->vtx[2].x = 640.0f;  w->vtx[2].y = 0.0f;  w->vtx[2].z = 1.0010000467300415f;  w->vtx[2].colour = 0;
        w->vtx[3].x = 0.0f;    w->vtx[3].y = 0.0f;  w->vtx[3].z = 1.0010000467300415f;  w->vtx[3].colour = 0;
        w->unk_50 = 96.0f;
        w->unk_54 = 240.0f;
        w->unk_58 = 1.0017000436782837f;
    }
}
