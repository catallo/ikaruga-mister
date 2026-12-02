/* stage3_fx.c: the stage 3 script's commands and the tasks they make (stage3_fx.h): the ships' task and its blink flag,
   the pause or the pulse (fx_make), the captions (two sprites faded in and out over 15 frames each) and the timer that
   takes a player from the stage's count when it runs out. */
#include "sdk.h"
#include "task.h"
#include "sprite.h"
#include "sprite2d.h"
#include "game.h"
#include "title.h"
#include "stage3_fx.h"

extern void stage3_ship_update(void *work);       /* 8C0D5390: the ships' update (the script's ships task; not this file's) */
extern void FUN_8c0d51f0(void *work);       /* 8C0D51F0: the ships' draw (another file's) */
extern Sint32 DAT_8c200e20;                 /* 8C200E20: the ships' blink: 0 shows the part's sprite, else only in the frames with bit 1 of DAT_8c200e24 */
extern SpritePos DAT_8c116f08;              /* 8C116F08: a caption's place (sprite 0x50300) */
extern SpritePos DAT_8c116efc;              /* 8C116EFC: a caption's place (sprites 0x50602 and 0x50704) */
extern SpritePos DAT_8c116ef0;              /* 8C116EF0: a caption's place (the others) */
extern SpritePos DAT_8c11718c;              /* 8C11718C: the pulse's sprite place (its sx and sy are set by the pulse's draw) */

/* 8C0D5458: the stage's ships: their task (update 8C0D5390, draw 8C0D51F0, work 0xC, list 3) with both parts' sprites
   not shown (their halfwords cleared) */
void stage3_ship_make(void)
{
    Stage3Ships *w;

    w = task_create(stage3_ship_update, FUN_8c0d51f0, 0xC, 3);
    if (w != 0) {
        w->shown[1] = 0;
        w->shown[0] = 0;
    }
}

/* 8C0D5484: the ships' blink flag (DAT_8c200e20) is set: 0 shows the part's sprite, otherwise the draw shows it only in
   the frames its counter has bit 1 set */
void stage3_ship_flag_set(Sint32 on)
{
    DAT_8c200e20 = on;
}

/* 8C0D5490: a caption's draw: its alpha in draw_color_a's low byte, 255 in the middle, going up over its first 15
   frames and down over its last 15; its two sprites (id and id + 1) at its place, at no angle */
void stage3_caption_draw(void *work)
{
    Stage3Caption *w;
    Uint16 count;
    Sint32 left;
    Sint32 alpha;

    w = work;
    count = w->count;
    left = (Sint32)w->frames - (Sint32)count;
    if (count < 15) {
        alpha = count * 255 / 15;
    } else if (left < 15) {
        alpha = left * 255 / 15;
    } else {
        alpha = 255;
    }
    ((Uint8 *)&draw_color_a)[3] = alpha;
    sprite_draw_pos(0x21000000, w->sprite, w->place, 0);
    sprite_draw_pos(0x21000000, w->sprite + 1, w->place, 0);
}

/* 8C0D550C: a caption's update: its count goes up by one; past its frames the task ends */
void stage3_caption_update(void *work)
{
    Stage3Caption *w;
    Uint16 count;

    w = work;
    count = w->count + 1;
    w->count = count;
    if (count > w->frames) {
        task_end(work);
    }
}

/* 8C0D5530: a caption: its task (update 8C0D550C, draw 8C0D5490, work 0xC, list 3), its sprite, its frames, its count
   from 0, and its place by the sprite: 0x50300 DAT_8c116f08, 0x50602 and 0x50704 DAT_8c116efc, the others DAT_8c116ef0 */
void stage3_caption_make(Uint32 id, Uint16 frames)
{
    Stage3Caption *w;

    w = task_create(stage3_caption_update, stage3_caption_draw, 0xC, 3);
    if (w != 0) {
        w->sprite = id;
        w->frames = frames;
        w->count = 0;
        if (id == 0x50300) {
            w->place = &DAT_8c116f08;
        } else if (id == 0x50602 || id == 0x50704) {
            w->place = &DAT_8c116efc;
        } else {
            w->place = &DAT_8c116ef0;
        }
    }
}

/* 8C0D55B4: the pause's count, a draw (so it counts while the game is paused): its work's frames go down; at 0 the
   pause ends (pause_end) and the task ends */
void stage3_pause_count(void *work)
{
    Sint32 *n;
    Sint32 v;

    n = work;
    v = *n - 1;
    *n = v;
    if (v == 0) {
        pause_end = 1;
        task_end(work);
    }
}

/* 8C0D55DC: the pulse's draw: its frames (the work's first word, low 6 bits, centred on 31) make a triangle v from 31 down
   to 0 and up; draw_color_a's low byte is v * 255 / 8, its scale sx = v * 0.4 / 32 + 3.8, sy = v * 0.2 / 32 + 0.5, and
   the sprite 0x50100 is drawn at its place (8C11718C) */
void stage3_pulse_draw(void *work)
{
    Sint32 v;

    v = (Sint32)(*(Uint32 *)work & 0x3F) - 0x1F;
    if (v < 0) {
        v = -v;
    }
    ((Uint8 *)&draw_color_a)[3] = v * 255 / 8;
    DAT_8c11718c.sx = (float)v * 0.4f / 32.0f + 3.8f;
    DAT_8c11718c.sy = (float)v * 0.2f / 32.0f + 0.5f;
    sprite_draw_pos(0x21000002, 0x50100, &DAT_8c11718c, 0);
}

/* 8C0D5678: the pulse's update: its frames go down; at 0 the task ends */
void stage3_pulse_update(void *work)
{
    Sint32 *n;
    Sint32 v;

    n = work;
    v = *n - 1;
    *n = v;
    if (v == 0) {
        task_end(work);
    }
}

/* 8C0D5694: the pause or the pulse: kind 0 sets the pause (g_paused_q 2) and makes the pause's task (no update, draw
   stage3_pause_count, work 8, list 3); kind 1 makes the pulse (update stage3_pulse_update, draw stage3_pulse_draw); the
   frames are the task's first word. Other kinds make nothing. */
void stage3_fx_make(Sint32 kind, Uint32 frames)
{
    Sint32 *w;

    w = 0;
    if (kind == 0) {
        g_paused_q = 2;
        w = task_create(0, stage3_pause_count, 8, 3);
    } else if (kind == 1) {
        w = task_create(stage3_pulse_update, stage3_pulse_draw, 8, 3);
    }
    if (w != 0) {
        *w = frames;
    }
}

/* 8C0D56F0: the stage's timer's update: its frames go down; at 0 a player is taken from the stage's count
   (players_dec_26) and the task ends */
void stage3_timer_update(void *work)
{
    Sint32 *n;
    Sint32 v;

    n = work;
    v = *n - 1;
    *n = v;
    if (v == 0) {
        players_dec_26();
        task_end(work);
    }
}

/* 8C0D571C: the stage's timer: its task (update 8C0D56F0, no draw, work 4, list 3), its frames */
void stage3_timer_make(Sint32 frames)
{
    Sint32 *w;

    w = task_create(stage3_timer_update, 0, 4, 3);
    if (w != 0) {
        *w = frames;
    }
}
