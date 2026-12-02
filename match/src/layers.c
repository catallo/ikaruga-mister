/* layers.c: the stage's layers: the three-strip layer (strips3_*: three strip sets scrolled while the stage position
   is up to 2500), the one-strip layer (strip_*: scrolled back until 2950), the row of tiles on the ground (tiles_*:
   a row of models moved by the camera's place, four or seven of them by the stage position), and the horizon (a
   ring of models, its draw). */
#include "sdk.h"
#include "task.h"
#include "model.h"
#include "object.h"
#include "camera.h"
#include "layers.h"

extern Float stage_pos;                                /* 8C1E7D64: the stage's position */
extern Sint32 g_frame_run;                             /* 8C174E04: frames of tasks run by game_frame */
extern Sint32 DAT_8c1e7e54;                            /* 8C1E7E54: the horizon's turn (a tween's value) */
extern Uint8 *DAT_8c1e3dac;                            /* 8C1E3DAC: a pointer to the bank's object for strips3 */
extern Uint8 *DAT_8c1e3e6c;                            /* 8C1E3E6C: a pointer to the bank's object for strip */
extern Uint8 DAT_8c0e710c[];                           /* 8C0E710C: the four parts the three-strip layer draws */
extern Uint8 DAT_8c0e71ac[];                           /* 8C0E71AC: the part the one-strip layer draws */
extern Uint8 stage_state_q[];                          /* 8C1E7D24: the stage script's state (the tiles' scroll at +0x15C) */

/* the object chain of a bank's model: its key (the part's group), its first child and its next sibling */
#define OBJ_KEY(o)   (*(Uint32 *)((Uint8 *)(o) + 4))
#define OBJ_CHILD(o) (*(Uint8 **)((Uint8 *)(o) + 0x2C))
#define OBJ_NEXT(o)  (*(Uint8 **)((Uint8 *)(o) + 0x30))


/* 8C09E050: the three-strip layer's draw: its four parts */
void strips3_draw(void *work)
{
    obj_draw_parts((ObjPart *)DAT_8c0e710c, 4);
}

/* 8C09E060: the three-strip layer's update: ends past stage position 2500; else, on every other frame, its three strip
   sets scroll by -1 (u) */
void strips3_update(void *work)
{
    Strips3 *s = work;
    Sint32 i;

    if (stage_pos > 2500.0f) {
        task_end(s);
        return;
    }
    if ((g_frame_run & 1) != 0) {
        for (i = 0; i < 3; i = i + 1) {
            cnk_strips_scroll(s->strips[i], -1, 0);
        }
    }
}

/* 8C09E0D8: the three-strip layer's end: its three strip sets are freed */
void strips3_end(void *work)
{
    Strips3 *s = work;

    cnk_strips_close(s->strips[0]);
    cnk_strips_close(s->strips[1]);
    cnk_strips_close(s->strips[2]);
}

/* 8C09E0FC: makes the three-strip layer (update strips3_update, draw strips3_draw, work 0xC, list 0): its first strip
   set is the bank's object's, its second the first sibling with the same key as that object, its third the first
   sibling after those with the second's key; the end is strips3_end */
void strips3_start(void)
{
    Strips3 *s;
    Uint8 *obj, *o;
    Uint32 key;

    s = task_create(strips3_update, strips3_draw, 0xC, 0);
    if (s != 0) {
        obj = *(Uint8 **)(DAT_8c1e3dac + 0x30);
        s->strips[0] = cnk_strips_open((NJS_CNK_OBJECT *)obj);
        key = OBJ_KEY(obj);
        for (o = OBJ_CHILD(obj); OBJ_KEY(o) == key; o = OBJ_NEXT(o)) {
        }
        s->strips[1] = cnk_strips_open((NJS_CNK_OBJECT *)o);
        key = OBJ_KEY(o);
        for (; OBJ_KEY(o) == key; o = OBJ_NEXT(o)) {
        }
        s->strips[2] = cnk_strips_open((NJS_CNK_OBJECT *)o);
        ((Task *)s - 1)->end = strips3_end;
    }
}

/* 8C09E178: a jump to strips3_start */
void strips3_start_thunk(void)
{
    strips3_start();
}

/* 8C09E184: the one-strip layer's draw: the model 0x80000 and the part */
void strip_draw(void *work)
{
    model_draw(0x40000000, 0x80000);
    obj_draw_parts((ObjPart *)DAT_8c0e71ac, 1);
}

/* 8C09E1B4: the one-strip layer's update: ends past stage position 2950; else its strips scroll by -1 (v) */
void strip_update(void *work)
{
    Strip *s = work;

    if (stage_pos <= 2950.0f) {
        cnk_strips_scroll(s->strips, 0, -1);
    } else {
        task_end(s);
    }
}

/* 8C09E1F8: the one-strip layer's end: its strips are closed */
void strip_end(void *work)
{
    Strip *s = work;

    cnk_strips_close(s->strips);
}

/* 8C09E204: makes the one-strip layer (update strip_update, draw strip_draw, work 8, list 0): its strips are the bank
   object's at +8 */
void strip_start(void)
{
    Strip *s;

    s = task_create(strip_update, strip_draw, 8, 0);
    if (s != 0) {
        s->strips = cnk_strips_open((NJS_CNK_OBJECT *)*(Uint8 **)(DAT_8c1e3e6c + 8));
        ((Task *)s - 1)->end = strip_end;
    }
}

/* 8C09E250: the row of tiles: placed at the camera-free place (z from the stage's scroll, 160 a tile); four tiles,
   or seven past stage position 6750, each drawn as a model 0x60001 and moved back by 160; past 6750 one more at -6250
   (model 0x60002) */
void tiles_draw(void *work)
{
    Sint32 t, k, z;
    Uint8 n, i;

    t = (Sint32)*(Float *)(stage_state_q + 0x15C) + 0x460;
    k = t / 160 + 1;
    z = k * 160 - 0x460;
    n = stage_pos > 6750.0f ? 7 : 4;
    njPushMatrixEx();
    njTranslate(0, 0.0f, 0.0f, (Float)z);
    for (i = 0; i < n; i = i + 1) {
        model_draw(0x40000000, 0x60001);
        njTranslate(0, 0.0f, 0.0f, -160.0f);
    }
    njPopMatrixEx();
    if (stage_pos > 6750.0f) {
        njPushMatrixEx();
        njTranslate(0, 0.0f, 0.0f, -6250.0f);
        model_draw(0x40000000, 0x60002);
        njPopMatrixEx();
    }
}

/* 8C09E378: the tiles' update: ends past stage position 7500 */
void tiles_update(void *work)
{
    if (stage_pos > 7500.0f) {
        task_end(work);
    }
}

/* 8C09E3A0: makes the tiles (update tiles_update, draw tiles_draw, work 4, list 0) */
void tiles_start(void)
{
    task_create(tiles_update, tiles_draw, 4, 0);
}

/* 8C09E7B8: makes the one-strip layer and the tiles */
void layers_start(void)
{
    strip_start();
    tiles_start();
}

/* 8C09E7D4: the horizon's draw: a model far off to the side (when the camera's turn is more than 0x1800 either way,
   drawn at the camera's place, 2000 lower) and a ring of models whose place turns by the sine of its angle; the ring
   has five models in the first case, four in the second */
void horizon_draw(void *work)
{
    Horizon *h = work;
    Sint32 a;
    Uint8 n, i;
    Float x, y, z, s;
    StageCamWork *cam;

    a = DAT_8c1e7e54 > 0 ? DAT_8c1e7e54 : -DAT_8c1e7e54;
    if (a > 0x1800) {
        cam = DAT_8c1e7e90;
        njPushMatrixEx();
        njTranslate(0, cam->pos[0], cam->pos[1] - 2000.0f, cam->pos[2]);
        njRotateZ(0, 0x1000);
        model_draw(0x40000000, 0x80000);
        njPopMatrixEx();
        n = 5;
        y = -(h->h * 0.5f) - 100.0f;
        z = h->h - 6250.0f + 200.0f;
    } else {
        n = 4;
        y = -(h->h * 0.5f);
        z = h->h - 6250.0f;
    }
    s = njSin(h->angle);
    x = -s * 250.0f;
    njPushMatrixEx();
    njTranslate(0, x, y, z);
    for (i = 0; i < n; i = i + 1) {
        model_draw(0x40000000, 0x70000);
        njTranslate(0, 0.0f, 100.0f, -200.0f);
    }
    njPopMatrixEx();
}
