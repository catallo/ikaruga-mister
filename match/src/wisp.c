/* wisp.c: the wisps. A wisp (wisp_create, task wisp_update, draw wisp_draw, list 4) flies by its speed until it
   leaves the field (its margin is 0 at creation), its area probe says it is in an area, or its anim ends. Its
   sprite is kind + the counter, its size flickers by 5e-5 a frame. wisp_aim makes one at an angle and a speed
   from the origin, of the kinds of wisp_aim_a to wisp_aim_c. */
#include "sdk.h"
#include "task.h"
#include "area.h"
#include "ikmath.h"
#include "sprite.h"
#include "camera.h"
#include "wisp.h"

extern Sint32 g_frame;                                /* 8C174E00: frames run (names_game.tsv) */
extern Uint8 stage_state_q[];                         /* 8C1E7D24: the stage script's state (script.h's) */
extern void FUN_8c090d34(void *work);                 /* 8C090D34: a wisp's end when its anim has ended (not named) */
extern void FUN_8c09093c(void *work);                 /* 8C09093C: a wisp's end on a hit (not named) */
extern void FUN_8c08a5e4(Sint32 n, void *anim);       /* 8C08A5E4: a wisp's anim, drawn (not named) */
extern void FUN_8c08a394(void *anim, Uint32 a, Uint32 b, Uint32 c, Uint32 d, Uint32 e);  /* 8C08A394: the anim */
extern Uint8 DAT_8c0e080c[];                          /* 8C0E080C: the anim's table */

/* 8C09150C: a wisp's update, as a bolt's: ends past the field's edges (30 by 40, plus its margin), when its anim
   ended (FUN_8c090d34), or its area probe is in an area or the stage flags say so (FUN_8c09093c); else it flies,
   and its counter goes up every other frame (0 to 3) */
void wisp_update(void *work)
{
    Wisp *w = work;
    Uint8 frame;

    if (w->x < -30.0f - w->bound || w->bound + 30.0f < w->x || w->y < -40.0f - w->bound ||
        w->bound + 40.0f < w->y) {
        task_end(w);
    } else if (*(Sint16 *)(w->anim + 8) == 0) {
        FUN_8c090d34(w);
        task_end(w);
    } else if (area_probe(&w->x) == 0 && w->anim[3] == 0 && (stage_state_q[0x2C] & 2) == 0) {
        w->x = w->x + w->vel[0];
        w->y = w->y + w->vel[1];
        frame = w->frame;
        w->frame = frame + 1;
        if ((frame & 1) != 0) {
            w->counter = w->counter + 1;
            w->counter = w->counter & 3;
        }
    } else {
        FUN_8c09093c(w);
        task_end(w);
    }
}

/* 8C091434: a wisp's draw: its place (z is its depth, less the camera's distance), its size with a flicker of 5e-5
   (up or down by the frame's parity, by the anim's byte), its sprite kind + counter (flags by the anim byte),
   then its anim */
void wisp_draw(void *work)
{
    Wisp *w = work;
    Float size;

    njPushMatrixEx();
    njTranslate(0, w->x, w->y, w->z - (Float)DAT_8c1e7e90->dist);
    size = w->size;
    if ((w->anim[2] & 1) != 0) {
        if ((g_frame & 1) != 0) {
            size = size - 5e-05f;
        } else {
            size = size + 5e-05f;
        }
    } else {
        if ((g_frame & 1) != 0) {
            size = size + 5e-05f;
        } else {
            size = size - 5e-05f;
        }
    }
    sprite_draw_here_z(size, ((w->anim[2] & 1) == 0 ? 0x10000 : 0) | 0x4800000, w->kind + w->counter, 0, 0);
    FUN_8c08a5e4(4, w->anim);
    njPopMatrixEx();
}

/* 8C09161C: makes a wisp at pos flying at vel (task wisp_update/wisp_draw, work 0x68, list 4): kind; its anim from
   p2 (its byte at +2); size from pos z (1.0005 for 0) */
Wisp *wisp_create(Sint32 kind, Uint32 p2, NJS_POINT3 *pos, Float *vel)
{
    Wisp *w;

    w = task_create(wisp_update, wisp_draw, 0x68, 4);
    if (w != 0) {
        w->x = pos->x;
        w->y = pos->y;
        w->z = 0.0f;
        if (pos->z == 0.0f) {
            w->size = 1.0005f;
        } else {
            w->size = pos->z;
        }
        w->vel[0] = vel[0];
        w->vel[1] = vel[1];
        w->vel[2] = vel[2];
        w->bound = 0.0f;
        w->counter = 0;
        w->frame = 0;
        w->kind = kind;
        FUN_8c08a394(w->anim, p2, 1, 1, (Uint32)DAT_8c0e080c, (Uint32)DAT_8c0e080c);
    }
    return w;
}

/* 8C0916E4: a wisp at pos flying at speed at the angle ang (its velocity from polar_point, through the identity
   matrix), of kind, with p2 for its anim */
void wisp_aim(Float speed, Sint32 kind, Uint32 p2, NJS_POINT3 *pos, Sint32 ang)
{
    NJS_POINT3 vel;

    njPushMatrixEx();
    njUnitMatrix(0);
    polar_point(speed, ang, &vel);
    njPopMatrixEx();
    wisp_create(kind, p2, pos, (Float *)&vel);
}

/* 8C091748: wisp_aim of kind 0x10300 */
void wisp_aim_a(Float speed, Uint32 p2, NJS_POINT3 *pos, Sint32 ang)
{
    wisp_aim(speed, 0x10300, p2, pos, ang);
}

/* 8C091764: wisp_aim of kind 0x10308 */
void wisp_aim_b(Float speed, Uint32 p2, NJS_POINT3 *pos, Sint32 ang)
{
    wisp_aim(speed, 0x10308, p2, pos, ang);
}

/* 8C091780: wisp_aim of kind 0x1030C */
void wisp_aim_c(Float speed, Uint32 p2, NJS_POINT3 *pos, Sint32 ang)
{
    wisp_aim(speed, 0x1030C, p2, pos, ang);
}
