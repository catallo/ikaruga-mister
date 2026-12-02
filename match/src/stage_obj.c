/* stage_obj.c: a stage object, a sprite at the screen's middle (stage_obj.h): its make, its update (wait, fade in, hold,
   fade out, end) and its draw (its alpha in draw_color_a and b; objects 0x5000A and B only in the first 24 frames of
   each 32). */
#include "sdk.h"
#include "task.h"
#include "sprite2d.h"
#include "game.h"
#include "sprite.h"
#include "stage_obj.h"

/* 8C0D0484: makes a stage object (task stage_obj_update, stage_obj_draw, work 0x1C, list 0): its place is 320 less x,
   240 high; its sprite is id with flags; it waits `wait` frames, fades in, holds `hold` frames, fades out */
void stage_obj_make(Float x, Uint32 flags, Uint32 id, Uint16 hold, Uint16 wait)
{
    StageObj *w;

    w = task_create(stage_obj_update, stage_obj_draw, 0x1C, 0);
    if (w != 0) {
        w->state = 0;
        w->alpha = 0;
        w->x = 320.0f - x;
        w->y = 240.0f;
        w->z = 1.0019f;
        w->flags = flags;
        w->id = id;
        w->hold = hold;
        w->wait = wait;
    }
}

/* 8C0D03FC: a stage object's update: state 0 waits, 1 fades in by 15 a frame to 255, 2 holds, 3 fades out to 0 and ends */
void stage_obj_update(void *work)
{
    StageObj *w = work;

    if (w->state == 0) {
        if (w->wait == 0) {
            w->state++;
        } else {
            w->wait--;
        }
    } else if (w->state == 1) {
        if (w->alpha < 0xFF) {
            w->alpha += 15;
        } else {
            w->state++;
        }
    } else if (w->state == 2) {
        w->hold--;
        if (w->hold == 0) {
            w->state++;
        }
    } else if (w->state == 3) {
        w->alpha -= 15;
        if (w->alpha == 0) {
            task_end(w);
        }
    }
}

/* 8C0D03A0: a stage object's draw: its alpha into draw_color_a's low byte and draw_color_b's top byte, then the sprite at
   its place; objects 0x5000A and 0x5000B are drawn only in the first 24 frames of each 32 */
void stage_obj_draw(void *work)
{
    StageObj *w = work;

    if ((w->id != 0x5000A && w->id != 0x5000B) || (g_frame & 0x1F) < 0x18) {
        draw_color_b = (Uint32)w->alpha << 24;
        *((Uint8 *)&draw_color_a + 3) = w->alpha;
        sprite_draw_pos(w->flags, w->id, (SpritePos *)&w->x, 0);
    }
}
