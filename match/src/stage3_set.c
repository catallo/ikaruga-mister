/* stage3_set.c: stage 3's set: the banks its script loads (by name, bank_load_ex) and frees, the floor grid of models
   (its draw, and its task that ends at stage 18000), the cue of four models that rise as the stage goes on (their
   sound at 0x100 once past the first threshold), the segment task (a strip that scrolls, wrapped at 800), the
   scene's start (its light, its fog and the fog's colour and fade) and the fog's fade at the opening (8C0AC3F0). */
#include "sdk.h"
#include "task.h"
#include "loader.h"
#include "model.h"
#include "fog.h"
#include "fog_lerp.h"
#include "light.h"
#include "sound.h"
#include "script.h"
#include "stage3_set.h"

#define STAGE_POS (*(Float *)((Uint8 *)&stage_state_q + 0x40))      /* stage_pos (8C1E7D64) */
#define CAM_F(o) (*(Float *)((Uint8 *)DAT_8c1e7e90 + (o)))           /* the camera's place: x 0x20, y 0x24, z 0x28 */

extern LoadEntry PTR_8c0f38cc[];        /* 8C0F38CC: BG00's table */
extern LoadEntry PTR_8c0f398c[];        /* 8C0F398C: BG01 */
extern LoadEntry PTR_8c0f3ae4[];        /* 8C0F3AE4: BG02 */
extern LoadEntry PTR_8c0f3808[];        /* 8C0F3808: OBJ00 */
extern LoadEntry PTR_8c0f3848[];        /* 8C0F3848: OBJ01 */
extern LoadEntry PTR_8c0f3b58[];        /* 8C0F3B58: BOSS */
extern Float DAT_8c0edca4[];            /* 8C0EDCA4: the cue's four thresholds (the first at 8C0EDCA4) */

/* 8C0AC164: stage 3's BG00 bank (8) by name, asynchronously if async */
void stage3_load_bg00(Sint32 async)
{
    bank_load_ex(async, "S03_BG00", 8, PTR_8c0f38cc);
}

/* 8C0AC17C: stage 3's BG01 bank (9) */
void stage3_load_bg01(Sint32 async)
{
    bank_load_ex(async, "S03_BG01", 9, PTR_8c0f398c);
}

/* 8C0AC194: stage 3's BG02 bank (10) */
void stage3_load_bg02(Sint32 async)
{
    bank_load_ex(async, "S03_BG02", 10, PTR_8c0f3ae4);
}

/* 8C0AC1AC: stage 3's OBJ00 bank (2) */
void stage3_load_obj00(Sint32 async)
{
    bank_load_ex(async, "S03_OBJ00", 2, PTR_8c0f3808);
}

/* 8C0AC1C4: stage 3's OBJ01 bank (3) */
void stage3_load_obj01(Sint32 async)
{
    bank_load_ex(async, "S03_OBJ01", 3, PTR_8c0f3848);
}

/* 8C0AC1DC: stage 3's BOSS bank (4) */
void stage3_load_boss(Sint32 async)
{
    bank_load_ex(async, "S03_BOSS", 4, PTR_8c0f3b58);
}

/* 8C0AC1F4: the stage's first banks: BG00 and BG01 synchronously, then OBJ01 and OBJ00 asynchronously */
void stage3_load_first(void)
{
    stage3_load_bg00(0);
    stage3_load_bg01(0);
    stage3_load_obj01(1);
    stage3_load_obj00(1);
}

/* 8C0AC224: frees BG00 (bank 8) */
void stage3_free_bg00(void)
{
    bank_free(8);
}

/* 8C0AC230: the stage's later banks: BG01, OBJ01 and OBJ00 synchronously, then BG02 and BOSS asynchronously */
void stage3_load_late(void)
{
    stage3_load_bg01(0);
    stage3_load_obj01(0);
    stage3_load_obj00(0);
    stage3_load_bg02(1);
    stage3_load_boss(1);
}

/* 8C0AC26C: BG02 and BOSS, synchronously */
void stage3_load_bg02_boss_now(void)
{
    stage3_load_bg02(0);
    stage3_load_boss(0);
}

/* 8C0AC288: frees OBJ00 (bank 2) and OBJ01 (bank 3) */
void stage3_free_obj(void)
{
    bank_free(2);
    bank_free(3);
}

/* 8C0AC2A0: frees BG01 (bank 9) */
void stage3_free_bg01(void)
{
    bank_free(9);
}

/* 8C0ABAC8: the floor grid, a 5 by 5 of models centred on the camera's place (x and z, each rounded down to 500),
   their cells at 500 apart; each cell is model 0x40000 or 0x40001 by its place (some cells 0x50003, 0x40001), and
   a model 0x40002 is drawn at the camera's place, turned and scaled */
void stage3_grid_draw(void *work)
{
    Sint32 col, row, st;
    Float x0, z, x;
    Sint32 i, j;

    col = (Sint32)CAM_F(0x20) / 500;
    x0 = (Float)(Sint32)((Float)(col * 500) - 1250.0f);
    row = (Sint32)CAM_F(0x28) / 500;
    row = row * 500;
    st = *(Sint32 *)((Uint8 *)&stage_state_q + 0x144);
    if (STAGE_POS <= 14250.0f) {
        if (st > 5000) {
            row = (Sint32)((Float)row - 1750.0f);
        } else {
            row = (Sint32)((Float)row - 1250.0f);
        }
    } else {
        row = (Sint32)((Float)row - 1750.0f);
    }
    z = (Float)row;
    for (i = 0; i < 5; i++) {
        x = x0;
        for (j = 0; j < 5; j++) {
            njPushMatrixEx();
            njTranslate(0, x, 0.0f, z);
            if (x == -5250.0f && z == -6750.0f) {
                model_draw(0x40000000, 0x50003);
            } else if (z == -8250.0f) {
                model_draw(0x40000000, 0x40001);
            } else if (z == -7750.0f && x == -6250.0f) {
                model_draw(0x40000000, 0x40001);
            } else if (STAGE_POS <= 10000.0f || 14000.0f <= STAGE_POS || (x != -5750.0f && z != -4750.0f)) {
                model_draw(0x40000000, 0x40000);
            } else {
                model_draw(0x40000000, 0x40001);
            }
            njPopMatrixEx();
            x = x + 500.0f;
        }
        z = z + 500.0f;
    }
    njPushMatrixEx();
    njTranslate(0, CAM_F(0x20), CAM_F(0x24), CAM_F(0x28));
    njRotateX(0, 0xFFFFE000);
    njScale(0, 0.225f, 0.225f, 0.225f);
    model_draw(0x40000000, 0x40002);
    njPopMatrixEx();
}

/* 8C0ABD30: the grid's update: it ends (task_end) once the stage is past 18000 */
void stage3_grid_update(void *work)
{
    if (STAGE_POS > 18000.0f) {
        task_end(work);
    }
}

/* 8C0ABD58: makes the grid's task (update stage3_grid_update, draw stage3_grid_draw, no room, list 0) */
void stage3_grid_start(void)
{
    task_create(stage3_grid_update, stage3_grid_draw, 0, 0);
}

/* 8C0ABD70: a jump to stage3_grid_start */
void stage3_grid_start_thunk(void)
{
    stage3_grid_start();
}

/* 8C0ABD7C: the cue's draw: its matrix pushed, moved to (-5250, 0, -6750); then four models in a row, 400 down
   each: the first always 0x50002, the others 0x50004 once the stage is past their threshold (8C0EDCA4's); each one
   has two models, 0x50000 at minus its rise and 0x50001 at its rise, both on the row's x (fr4 from the work's rise) */
void stage3_cue_draw(void *work)
{
    Stage3Cue *c = work;
    Sint32 k;

    njPushMatrixEx();
    njTranslate(0, -5250.0f, 0.0f, -6750.0f);
    for (k = 0; k < 4; k++) {
        if (k == 0) {
            model_draw(0x40000000, 0x50002);
        } else if (STAGE_POS > DAT_8c0edca4[k - 1]) {
            model_draw(0x40000000, 0x50004);
        }
        njTranslate(0, 0.0f, -400.0f, 0.0f);
        njPushMatrixEx();
        njTranslate(0, -c->rise[k], 0.0f, 0.0f);
        model_draw(0x40000000, 0x50000);
        njPopMatrixEx();
        njPushMatrixEx();
        njTranslate(0, c->rise[k], 0.0f, 0.0f);
        model_draw(0x40000000, 0x50001);
        njPopMatrixEx();
    }
    njPopMatrixEx();
}

/* 8C0ABEBC: the cue's update: it ends (task_end) once the stage is past 19600. Its sound (0x100, no place) plays once,
   when the stage passes the first threshold. Each of its four rises by its rate (up to 1.0, 0.05 a frame) once the
   stage has passed that threshold */
void stage3_cue_update(void *work)
{
    Stage3Cue *c = work;
    Sint32 i;

    if (STAGE_POS > 19600.0f) {
        task_end(work);
        return;
    }
    if (c->on == 0 && STAGE_POS > DAT_8c0edca4[0]) {
        snd_midi_play(0, 0x100);
        c->on = 1;
    }
    for (i = 0; i < 4; i++) {
        if (STAGE_POS > DAT_8c0edca4[i]) {
            if (c->rate[i] < 1.0f) {
                c->rate[i] = c->rate[i] + 0.05f;
            }
            c->rise[i] = c->rate[i] + c->rise[i];
        }
    }
}

/* 8C0ABF68: makes the cue's task (update stage3_cue_update, draw stage3_cue_draw, 0x24 bytes of work, list 0) and
   clears its work: the flag, the heights and the rates */
void stage3_cue_start(void)
{
    Stage3Cue *c;
    Sint32 i;

    c = task_create(stage3_cue_update, stage3_cue_draw, 0x24, 0);
    if (c != 0) {
        c->on = 0;
        for (i = 0; i < 4; i++) {
            c->rise[i] = 0.0f;
        }
        for (i = 0; i < 4; i++) {
            c->rate[i] = 0.0f;
        }
    }
}

/* 8C0ABFC0: a jump to stage3_cue_start */
void stage3_cue_start_thunk(void)
{
    stage3_cue_start();
}

/* 8C0ABFCC: the segment's draw: its matrix pushed, moved to (-5250, -1600, its place - 7550); when the stage is before
   19550 a model 0x60000 at -800 more, then three models 0x60000, 800 apart */
void stage3_seg_draw(void *work)
{
    Stage3Seg *s = work;
    Sint32 i;

    njPushMatrixEx();
    njTranslate(0, -5250.0f, -1600.0f, (s->pos - 6750.0f) - 800.0f);
    if (STAGE_POS < 19550.0f) {
        njPushMatrixEx();
        njTranslate(0, 0.0f, 0.0f, -800.0f);
        model_draw(0x40000000, 0x60000);
        njPopMatrixEx();
    }
    for (i = 0; i < 3; i++) {
        model_draw(0x40000000, 0x60000);
        njTranslate(0, 0.0f, 0.0f, 800.0f);
    }
    njPopMatrixEx();
}

/* 8C0AC118: makes the segment's task (update stage3_seg_update, draw stage3_seg_draw, 0xC bytes, list 0) and sets
   its state 0, its place 150 and its speed 0 */
void stage3_seg_start(void)
{
    Stage3Seg *s;

    s = task_create(stage3_seg_update, stage3_seg_draw, 0xC, 0);
    if (s != 0) {
        s->state = 0;
        s->pos = 150.0f;
        s->speed = 0.0f;
    }
}

/* 8C0AC158: a jump to stage3_seg_start */
void stage3_seg_start_thunk(void)
{
    stage3_seg_start();
}

/* 8C0AC0A4: the segment's update: state 0 goes to 1 once the stage is past 19600; in state 1 its speed grows by
   0.0025 up to 0.25. Its place goes on by its speed, and is taken back by 800 when it is past 800 */
void stage3_seg_update(void *work)
{
    Stage3Seg *s = work;

    if (s->state == 0) {
        if (STAGE_POS > 19600.0f) {
            s->state = s->state + 1;
        }
    } else if (s->state == 1) {
        if (0.25f > s->speed) {
            s->speed = s->speed + 0.0025f;
        }
    }
    s->pos = s->pos + s->speed;
    if (s->pos > 800.0f) {
        s->pos = s->pos - 800.0f;
    }
}

/* 8C0AC2AC: the stage's start for the set: the light's values (its direction 0xC000 turned about X, colours, ambient),
   the fog (near -130.2, far -210, the colour (100, 125, 155) and the fade 0.5, then the fog table on, not the fade) */
void stage3_init(void)
{
    Uint8 *st = (Uint8 *)&stage_state_q;

    light.ax = 0xC000;
    light.ay = 0;
    light.r = 1.0f;
    light.g = 1.0f;
    light.b = 1.0f;
    light.inten = 1.0f;
    light.ambient = 0.25f;
    light.mr = 1.0f;
    light.mg = 1.0f;
    light.mb = 1.0f;
    light.ar = 0.3f;
    light.ag = 0.48f;
    light.ab = 0.5f;
    *(Float *)(st + 0x10C) = -130.2f;
    *(Float *)(st + 0x110) = -210.0f;
    *(Float *)(st + 0x114) = 0.5f;
    st[0x108] = 100;
    st[0x109] = 125;
    st[0x10A] = 155;
    fog_range(*(Float *)(st + 0x10C), *(Float *)(st + 0x110));
    fog_color(st[0x108], st[0x109], st[0x10A]);
    fog_fade_set(*(Float *)(st + 0x114));
    fog_mode = 0;
    fog_on = 1;
}

/* 8C0AC3F0: the fog fades (over 360 frames) to the fog's table of values: 160, 100, 80, -80, -220, 0. 8C0AC3F0 loads
   the first value and falls into 8C0AC3F4, which makes the array and the call */
void stage3_fog_fade(void)
{
    Float to[6];

    to[0] = 160.0f;
    to[1] = 100.0f;
    to[2] = 80.0f;
    to[3] = -80.0f;
    to[4] = -220.0f;
    to[5] = 0.0f;
    fog_fade_to(to, 0x168);
}
