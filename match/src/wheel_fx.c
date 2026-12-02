/* wheel_fx.c: the effects of the boss wheel (wheel_fx.h). A glow stands at each arm while the wheel's state
   calls for it (wheel_glow_make); the sparks (wheel_sparks, 16 spins round the wheel's matrices every other frame)
   and the pieces (wheel_pieces, 16 pieces from its places) are made by the wheel's states; the watch (wheel_watch_make)
   is a task on list 3 that ends when the wheel's phase is past 7. */
#include "sdk.h"
#include "task.h"
#include "model.h"
#include "sprite.h"
#include "spin_fx.h"
#include "piece_fx.h"
#include "wheel_fx.h"

#define WHEEL_U8(w, o) (*(Uint8 *)((Uint8 *)(w) + (o)))     /* a byte of the wheel (by its offset) */

extern Uint32 draw_color_a;                  /* 8C0DD998: the colour the sprites are drawn in; its byte 3 is the alpha */
extern Sint32 rand16(void);                  /* 8C079530 */
extern Float rand_f(void);                   /* 8C07954C */
extern Sint32 g_frame_run;                   /* 8C174E04: the frames the tasks have run */

/* 8C0BA074: a glow's draw: its size (size * scale * (1 + 0.125 * rand_f)) in each of the wheel's 16 matrices (at +0x3BC,
   0x40 apart), a sprite drawn there in colour 0x21000000 | alpha, with flags 0x840000 or 0x870000 by the matrix's parity */
void wheel_glow_draw(void *work)
{
    WheelGlow *g = work;
    BossWheel *w = g->wheel;
    Float local[2];
    Sint32 i;
    Uint32 flags;

    local[0] = g->size * g->scale * (rand_f() * 0.125f + 1.0f);
    local[1] = local[0];
    ((Uint8 *)&draw_color_a)[3] = g->alpha;
    njPushMatrixEx();
    for (i = 0; i < 16; i++) {
        njSetMatrix(0, (NJS_MATRIX *)((Uint8 *)w + 0x3BC + 0x40 * i));
        if ((i & 1) == 0) {
            flags = 0x840000;
        } else {
            flags = 0x870000;
        }
        sprite_draw_here(flags | 0x21000000, g->sprite, (NJS_POINT2 *)local, 0);
    }
    njPopMatrixEx();
}

/* 8C0BA14C: a glow's update: while the wheel is alive, its alpha counts up by 5 (to 255) and its size up by 0.0125 (to 1)
   until the wheel's flag 6 is set; then it fades: its alpha down by 20 and its size by 0.95, and at alpha 20 or less the
   wheel's flag 0x3B1 is cleared and the glow ends. A wheel that has ended ends the glow */
void wheel_glow_update(void *work)
{
    WheelGlow *g = work;
    BossWheel *w = g->wheel;

    if (((Task *)w - 1)->dying != 0) {
        task_end(work);
        return;
    }
    if (g->state == 0) {
        if (WHEEL_U8(w, 6) == 0) {
            if (g->alpha < 255) {
                g->alpha = g->alpha + 5;
            }
            if (g->size < 1.0f) {
                g->size = g->size + 0.0125f;
            }
        } else {
            g->state = 1;
        }
    } else if (g->state == 1) {
        if (g->alpha > 20) {
            g->alpha = g->alpha - 20;
            g->size = g->size * 0.95f;
        } else {
            WHEEL_U8(w, 0x3B1) = 0;
            task_end(work);
        }
    }
}

/* 8C0BA1F4: makes a glow for the wheel (task wheel_glow_update, draw wheel_glow_draw, list 4, work 0x14): state 0, the
   wheel, the scale, size 0, alpha 0, the sprite */
void wheel_glow_make(BossWheel *w, Sint32 sprite, Float scale)
{
    WheelGlow *g = task_create(wheel_glow_update, wheel_glow_draw, 0x14, 4);

    if (g != 0) {
        g->state = 0;
        g->wheel = w;
        g->scale = scale;
        g->size = 0.0f;
        g->alpha = 0;
        g->sprite = sprite;
    }
}

/* 8C0BA244: the wheel's sparks, every other frame (while g_frame_run's bit 0 is clear): for each of the wheel's 16
   matrices, a spin (spin_create: flags 2 for the even ones and 0 for the odd, the wheel as owner, its stop byte at +0x3B0,
   its offset and decay from +0x3B4 and +0x3B8, scale 0.025, two random numbers) */
void wheel_sparks(BossWheel *w)
{
    Sint32 i;
    Sint32 flags;
    Uint32 r1;
    Uint32 r2;

    if ((g_frame_run & 1) == 0) {
        for (i = 0; i < 16; i++) {
            if ((i & 1) == 0) {
                flags = 2;
            } else {
                flags = 0;
            }
            r1 = rand16();
            r2 = rand16();
            spin_create(flags, *(Float *)((Uint8 *)w + 0x3B4), *(Float *)((Uint8 *)w + 0x3B8), 0.025f, w,
                        (Uint8 *)w + 0x3B0, (Uint8 *)w + 0x3BC + 0x40 * i, r1, r2);
        }
    }
}

/* 8C0BA300: the wheel's pieces: sixteen, each from its own place (the wheel's +0x78 plus 12 a piece), of kind 4 (even)
   or 7 (odd), speed 1 and size 20 */
void wheel_pieces(BossWheel *w)
{
    Sint32 i;

    for (i = 0; i < 16; i++) {
        if ((i & 1) == 0) {
            piece_spawn(4, w, (NJS_POINT3 *)((Uint8 *)w + 0x78 + 12 * i), 1.0f, 20.0f);
        } else {
            piece_spawn(7, w, (NJS_POINT3 *)((Uint8 *)w + 0x78 + 12 * i), 1.0f, 20.0f);
        }
    }
}

/* 8C0BA350: the watch's update: ends its task when the wheel's phase (its byte 5) is above 7 */
void wheel_watch_update(void *work)
{
    BossWheel *w = *(BossWheel **)work;

    if (WHEEL_U8(w, 5) > 7) {
        task_end(work);
    }
}

/* 8C0BA370: makes the watch for a wheel (task wheel_watch_update, list 3, work 4 bytes: the wheel); returns its work */
void *wheel_watch_make(BossWheel *w)
{
    BossWheel **p = task_create(wheel_watch_update, 0, 4, 3);

    if (p != 0) {
        *p = w;
    }
    return p;
}
