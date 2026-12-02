/* spark_arc.c: the sparks of the figure-eight controller (fig8_boss.c): a spark's piece made at its place, and a spark's
   step, which flies its place along a half turn of sine from one place to another, and fires wisps from it. */
#include "sdk.h"
#include "piece_fx.h"
#include "wisp.h"
#include "aim.h"
#include "spark_arc.h"

extern Uint32 DAT_8c114484[2];              /* 8C114484: the grow pair a spark's piece starts with */
extern Sint32 rand16(void);                 /* 8C079530 */
extern Float rand_f(void);                  /* 8C07954C: -1 to 1 */
extern Float DAT_8c114450[2];               /* 8C114450: a spark's start x, by side */
extern Float DAT_8c114460[2];               /* 8C114460: a spark's start y, by side */
extern Uint16 DAT_8c114470[5];              /* 8C114470: the fire times of a fan spark, by index */
extern Uint8 DAT_8c11447c[5];               /* 8C11447C: the fire times of an aim spark, by index (the first is the flight's half) */

/* 8C0C6B44: a spark's piece: piece_create with size 1.001, flags 7 (or 4 when wide is set) with bit 0x80, its parent the
   spark's work, its place at +0x180, the grow pair from 8C114484, a random number */
void spark_piece_make(Uint8 *work, Uint8 wide)
{
    Uint32 grow[2];
    Uint8 flags;

    grow[0] = DAT_8c114484[0];
    grow[1] = DAT_8c114484[1];
    if (wide == 0) {
        flags = 7;
    } else {
        flags = 4;
    }
    piece_create(1.001f, flags | 0x80, work, (NJS_POINT3 *)(work + 0x180), (Float *)grow, rand16());
}

/* 8C0C6488: a spark's step, a fan: at make its from and to places are by side, its aim 0x8000. The arc (angle +0x80 a
   frame, to 0x4000) mixes from and to by the sine; then, every fire time (the table at 8C114470 by its index, the flight's
   half to start), it fires five wisps from its place, with speed 0.35 + 0.025 * rand_f, at the aim plus a random angle
   (0x7FF), the aim turned by a spread (side 0: a random one of its counter's two bits). The aim turns toward its place. */
Sint32 spark_fan_step(SparkArc *s)
{
    Uint16 limit[5];
    Uint8 st = s->state;
    Sint32 aim;
    Sint32 kind;
    Sint32 i;

    limit[0] = DAT_8c114470[0];
    limit[1] = DAT_8c114470[1];
    limit[2] = DAT_8c114470[2];
    limit[3] = DAT_8c114470[3];
    limit[4] = DAT_8c114470[4];
    if (st == 0) {
        s->from[0] = DAT_8c114450[s->side];
        s->from[1] = DAT_8c114460[s->side];
        s->from[2] = 20.0f;
        s->to[0] = s->from[0];
        s->to[1] = s->from[1];
        s->to[2] = 0.0f;
        s->unk_28 = 0;
        s->aim = 0x8000;
        s->unk_30 = 0;
        s->angle_t = 0;
        s->state++;
    }
    if (st <= 1) {
        s->angle_t += 0x80;
        if (s->angle_t < 0x4000) {
            Float k = njSin(s->angle_t);
            Float m = 1.0f - k;

            s->place[0] = k * s->to[0] + s->from[0] * m;
            s->place[1] = k * s->to[1] + s->from[1] * m;
            s->place[2] = k * s->to[2] + s->from[2] * m;
        } else {
            s->place[0] = s->to[0];
            s->place[1] = s->to[1];
            s->place[2] = s->to[2];
            s->angle_t = 0;
            s->timer = 0;
            if (s->side == 0) {
                s->timer = limit[s->index] >> 1;
                s->counter = 3;
            } else {
                s->counter = 0;
            }
            s->state++;
        }
    } else if (st == 2) {
        s->timer++;
        if (limit[s->index] < s->timer) {
            if ((s->side & 1) == 0) {
                kind = 0x11;
            } else {
                kind = 0x22;
            }
            aim = s->aim;
            if ((s->counter & 3) == 1) {
                aim = aim + (rand16() & 0xFFF) + 0xC00;
            } else if ((s->counter & 3) == 3) {
                aim = aim - ((rand16() & 0xFFF) + 0xC00);
            }
            for (i = 0; i < 5; i++) {
                Float r = rand_f();

                wisp_aim_a(r * 0.025f + 0.35f, kind, (NJS_POINT3 *)s->wisp_pos, (rand16() & 0x7FF) + aim);
            }
            s->timer = 0;
            s->counter++;
        }
    }
    s->aim = aim_turn_to(2, s->place, s->aim, 0x80);
    return 0;
}

/* 8C0C690C: a spark's step, an aim: at make its from and to places are by side, its aim 0x8000. Its arc as the fan's;
   then, from the fire time (the table at 8C11447C by its index, the first entry halved for side 0), every fire time it
   fires one wisp at speed 0.5 from its place, at its aim (turned, most times, by a random angle about 0x2800) and its
   timer clears; the aim turns toward its place. */
Sint32 spark_aim_step(SparkArc *s)
{
    Uint8 limit[5];
    Uint8 st = s->state;
    Sint32 aim;
    Sint32 kind;
    Sint32 i;

    for (i = 0; i < 5; i++) {
        limit[i] = DAT_8c11447c[i];
    }
    if (st == 0) {
        if (s->side == 0) {
            s->from[0] = -25.0f;
            s->to[0] = -17.5f;
        } else {
            s->from[0] = 25.0f;
            s->to[0] = 17.5f;
        }
        s->from[1] = 32.5f;
        s->from[2] = 20.0f;
        s->to[1] = 27.5f;
        s->to[2] = 0.0f;
        s->unk_28 = 0;
        s->aim = 0x8000;
        s->unk_30 = 0;
        s->angle_t = 0;
        s->state++;
    }
    if (st <= 1) {
        s->angle_t += 0x80;
        if (s->angle_t < 0x4000) {
            Float k = njSin(s->angle_t);
            Float m = 1.0f - k;

            s->place[0] = k * s->to[0] + s->from[0] * m;
            s->place[1] = k * s->to[1] + s->from[1] * m;
            s->place[2] = k * s->to[2] + s->from[2] * m;
        } else {
            s->place[0] = s->to[0];
            s->place[1] = s->to[1];
            s->place[2] = s->to[2];
            s->angle_t = 0;
            s->timer = 0;
            if (s->side == 0) {
                s->timer = DAT_8c11447c[0] >> 1;
            }
            s->state++;
        }
    } else if (st == 2) {
        s->timer++;
        if (limit[s->index] <= s->timer) {
            if (s->side == 0) {
                kind = 0x22;
            } else {
                kind = 0x11;
            }
            aim = s->aim;
            if ((s->timer & 0x7F) != 0) {
                if ((s->timer & 0x10) == 0) {
                    aim = aim - ((rand16() & 0x3FFF) - 0x2800);
                } else {
                    aim = aim + ((rand16() & 0x3FFF) - 0x2800);
                }
            }
            wisp_aim_a(0.5f, kind, (NJS_POINT3 *)s->wisp_pos, aim);
            s->timer = 0;
        }
    }
    s->aim = aim_turn_to(2, s->place, s->aim, 0x80);
    return 0;
}
