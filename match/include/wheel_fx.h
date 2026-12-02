/* wheel_fx.h: the effects of the boss wheel (match/src/wheel_fx.c): the glow at each arm (WheelGlow, a task on list 4),
   the sparks and the pieces the wheel's states make, and the watch that ends when the wheel's phase passes 7. */
#ifndef WHEEL_FX_H
#define WHEEL_FX_H

#include "sdk.h"
#include "boss_wheel.h"

/* a glow's work (0x14 bytes, a task on list 4; update wheel_glow_update, draw wheel_glow_draw) */
typedef struct WheelGlow {
    BossWheel *wheel;               /* +0x00: the wheel it is for (its matrices are drawn with it) */
    Uint8 alpha;                    /* +0x04: the byte put in draw_color_a; counts up by 5 to 255, then down by 20 */
    Uint8 state;                    /* +0x05: 0 growing, 1 fading, else nothing */
    Uint8 pad_06[2];
    Sint32 sprite;                  /* +0x08: the sprite drawn (its id) */
    Float size;                     /* +0x0C: the glow's size, grows to 1 by 0.0125, shrinks by 0.95 when fading */
    Float scale;                    /* +0x10: the scale the make is given (fr4) */
} WheelGlow;

void wheel_glow_draw(void *work);                                      /* 8C0BA074 */
void wheel_glow_update(void *work);                                    /* 8C0BA14C */
void wheel_glow_make(BossWheel *w, Sint32 sprite, Float scale);        /* 8C0BA1F4 */
void wheel_sparks(BossWheel *w);                                       /* 8C0BA244 */
void wheel_pieces(BossWheel *w);                                       /* 8C0BA300 */
void wheel_watch_update(void *work);                                   /* 8C0BA350 */
void *wheel_watch_make(BossWheel *w);                                  /* 8C0BA370 */

#endif
