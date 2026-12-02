/* fig8_boss.c: the figure-eight controller (its task is 0x4608 bytes, made by 8C0C7EB4): its drift and its sparks, and its end. */
#include "sdk.h"
#include "model.h"
#include "fig8_boss.h"
#include "fig8_fan.h"
#include "fig8_spark.h"

extern void FUN_8c0cbff0(void);              /* 8C0CBFF0: the controller's rest of its end (not yet named) */
extern Sint32 spark_fan_step(void *s);       /* 8C0C6488: a spark's step, a fan (spark_arc.c) */

/* 8C0C66FC: the figure-eight controller's step: its angle turns 0x80 a frame and its place sways on the sine and the
   cosine, at a speed that rises to 2.5; then its state: 0 starts the sparks' count, 1 waits 60 frames, 2 fires a spark
   from each side in turn (one every gap frames), and its fans are made at frame 0x180 */
void fig8_step(Fig8Boss *w)
{
    Uint8 side;

    w->move_x = w->x;
    w->move_y = w->y;
    if (w->speed < 2.5f) w->speed = w->speed + 0.0125f;
    w->angle = w->angle + 0x80;
    w->x = w->speed * njSin(w->angle);
    w->y = w->speed * njCos(w->angle << 1) + 35.0f;
    w->move_x = w->x - w->move_x;
    w->move_y = w->y - w->move_y;
    if (w->state == 0) {
        w->timer = 0;
        w->count = w->gap;
        w->state++;
    } else if (w->state != 1) {
        if (w->state == 2) {
            if (w->count == w->gap) {
                side = w->side;
                if (w->done[side] == 0) {
                    fig8_spark_make(w, side == 0, w->place[side], side == 0 ? 0x6000 : 0xa000, 0.25f, 0.5f);
                }
                w->side = (w->side + 1) & 1;
                w->count = 0;
            } else {
                w->count++;
            }
        }
        goto end;
    }
    if (w->timer == 60) {
        w->unk_3c4 &= 0xff7d;
        w->unk_404 &= 0xff7d;
        w->flag_04 = 1;
        w->timer = 0;
        w->state++;
    }
end:
    if (w->flag_04 != 0 && w->timer == 0x180) {
        fig8_fan_make(w, spark_fan_step, 0, 0);
        fig8_fan_make(w, spark_fan_step, 1, 1);
    }
    w->timer++;
}

/* 8C0C7E90: the figure-eight controller's end: its model's nodes (at +0x604) closed, then 8C0CBFF0 */
void fig8_end(void *work)
{
    model_nodes_close(*(ModelNode **)((Uint8 *)work + 0x604));
    FUN_8c0cbff0();
}
