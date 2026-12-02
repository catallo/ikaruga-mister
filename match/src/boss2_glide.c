/* boss2_glide.c: a gliding piece of the second boss, a 0x44-byte task on list 1 (boss2_glide_make, update
   boss2_glide_update, draw boss2_glide_draw). It moves at its speed each frame. Its speed across eases by 0.001 a frame:
   down to -0.05 on side 0, up to 0.05 otherwise. Once it is below its height (y_limit) on side 0, not kind, its
   sound (0x102) plays once. It is an area probe at its place each frame, and ends below -70. */
#include "sdk.h"
#include "task.h"
#include "sound.h"
#include "area.h"
#include "camera.h"
#include "model.h"
#include "boss2_glide.h"

/* 8C0AA8FC: the piece's update: ends (task_end) below -70; else the sound and the speed across, its place moves by its
   speed, and it is probed as an area */
void boss2_glide_update(void *work)
{
    Boss2Glide *w = work;

    if (-70.0f > w->y) {
        task_end(w);
        return;
    }
    if (w->side == 0 && w->kind == 0 && w->snd_due != 0 && w->y < w->y_limit) {
        snd_midi_play(0, 0x102);
        w->snd_due = 0;
    }
    if (w->y < w->y_limit) {
        if (w->side == 0) {
            if (w->dx > -0.05f) {
                w->dx = w->dx - 0.001f;
            }
        } else {
            if (w->dx < 0.05f) {
                w->dx = w->dx + 0.001f;
            }
        }
    }
    w->x = w->x + w->dx;
    w->y = w->y + w->dy;
    area_add(&w->x, (Area *)&w->box);
}

/* 8C0AA874: the piece's draw: its model (bank 6, model 1) at its place less the camera's distance, turned about X, and
   about Y when its side is set */
void boss2_glide_draw(void *work)
{
    Boss2Glide *w = work;

    njPushMatrixEx();
    njTranslate(0, w->x, w->y, w->z - (Float)DAT_8c1e7e90->dist);
    njRotateX(0, 0x4000);
    if (w->side != 0) {
        njRotateY(0, 0x8000);
    }
    model_draw(1, 0x60001);
    njPopMatrixEx();
}

/* 8C0AA9F0: makes a gliding piece from the spec (task on list 1): its place (+0, +4, +8), its speeds (+0x18, +0x1C), the
   spec's +0x20 and its height (+0x24), its kind (+0x39) and side (+0x3A); its box is the side's four points. Returns it
   (0 when there is no room) */
Boss2Glide *boss2_glide_make(Sint32 *spec)
{
    Uint8 *s = (Uint8 *)spec;
    Boss2Glide *w = task_create(boss2_glide_update, boss2_glide_draw, 0x44, 1);

    if (w != 0) {
        w->x = *(Float *)(s + 0);
        w->y = *(Float *)(s + 4);
        w->z = *(Float *)(s + 8);
        w->dx = *(Float *)(s + 0x18);
        w->dy = *(Float *)(s + 0x1C);
        w->unk_14 = *(Float *)(s + 0x20);
        w->y_limit = *(Float *)(s + 0x24);
        w->kind = s[0x39];
        w->unk_1e = 0;
        w->side = s[0x3A];
        w->unk_20 = 0;
        if (w->side == 0) {
            w->snd_due = 1;
            box_init(&w->box, (Float *)0x8C0E8900, 4);
        } else {
            w->snd_due = 0;
            box_init(&w->box, (Float *)0x8C0E8920, 4);
        }
    }
    return w;
}
