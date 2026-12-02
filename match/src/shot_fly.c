/* shot_fly.c: the pieces a ship's shot throws off (piece_make, the task maker; piece_make_fly: a 6DF8 task whose update piece_move carries it on
   at its velocity and ends it off the field; piece_make_fall, which also sinks 0.15 a frame) and the flying shots
   (shot_fly_make: a task on list 3, work 0x4C, update shot_fly_update: it flies down the side from its place at its
   speed, and five times a frame throws off pieces (piece_make_glow) while the fire bits allow it; it ends below -50).
   shot_flares_make chooses the flak sprites a piece carries by its kind. */
#include "sdk.h"
#include "task.h"
#include "game.h"
#include "collide.h"
#include "area.h"
#include "body.h"
#include "shot_fly.h"

extern void shot_part_update(void *work);                 /* 8C0A6CA4: a shot part's update (piece_make's task) */
extern void shot_part_draw(void *work);                  /* 8C0A6BF8: a shot part's draw */
extern Float DAT_8c0e86c8[];                             /* 8C0E86C8: the piece's box points (four, x and y) */
extern Sint32 DAT_8c0e8738;                              /* 8C0E8738: the part's constant data (passed to part_make) */
void hit_marker_make(void *owner, void *a, void *b, void *c, Float f);   /* 8C0A68F0 */
extern void flak_make(void *owner, Uint32 kind, Sint32 side, Sint32 mask);   /* 8C0A6B54: a flak of a kind */
extern void shot_edge_update(void *work);                  /* 8C0A73CC: a piece's edge sparks (a task) */
extern Uint8 DAT_8c174e18;                                 /* 8C174E18: the stage setting (1: the second flak) */
extern void task_end(void *work);                          /* 8C079474 */

/* 8C0A6DF8: makes a piece (a task: update shot_part_update, draw shot_part_draw, work 0xF4 + extra, list 1) from
   the shot spec: its values zeroed, its box from the four points (DAT_8c0e86c8) turned by the spec's angle (+0x20);
   its part made by part_make, with model 0x30003, its height 0x8000 when the spec's flag 1 is set, and its marker
   (hit_marker_make); or, when the spec's flag 2 is set, its part set up by part_setup with model 0x30005 and no
   marker. Returns it, or 0 when there is no room */
void *piece_make(void *spec, Sint32 extra)
{
    Uint8 *p = task_create(shot_part_update, shot_part_draw, extra + 0xF4, 1);

    if (p != 0) {
        Uint32 *d = (Uint32 *)(p + 0x68);
        Uint32 *src = (Uint32 *)DAT_8c0e86c8;

        p[0xA0] = 0;
        *(Float *)(p + 0xA4) = 0.0f;
        d[0] = src[0];
        d[1] = src[1];
        d[2] = src[2];
        d[3] = src[3];
        d[4] = src[4];
        d[5] = src[5];
        d[6] = src[6];
        d[7] = src[7];
        box_init((HitBox *)(p + 0x88), (Float *)(p + 0x68), 4);
        area_rotate((Area *)(p + 0x88), DAT_8c0e86c8, *(Sint32 *)(p + 0x20));
        if ((((Uint8 *)spec)[0x38] & 2) == 0) {
            part_make(p, spec, 0x14, 0, (Sint32)&DAT_8c0e8738);
            *(Sint32 *)(p + 0xA8) = 0x30003;
            *(Sint32 *)(p + 0x1C) = (((Uint8 *)spec)[0x38] & 1) ? 0x8000 : 0;
            hit_marker_make(p, p + 0xB0, p + 0x28, p + 8, 40.0f);
        } else {
            part_setup(p, spec, 0x14, 0, (Sint32)&DAT_8c0e8738);
            *(Sint32 *)(p + 0xA8) = 0x30005;
            *(Sint32 *)(p + 0x1C) = 0;
        }
        *(Uint8 **)(p + 0xF0) = p + 0xF4;
    }
    return p;
}

/* 8C0A6F68: a piece's update: its place moves by its velocity; it ends (returns 1) when it has gone off the field
   (below -45, or past 34.5 to either side) and its kill byte is set */
Sint32 piece_move(void *work)
{
    Uint8 *p = work;
    Float *x = (Float *)(p + 4);
    Float *y = (Float *)(p + 8);

    *x = *x + *(Float *)(p + 0x10);
    *y = *y + *(Float *)(p + 0x14);
    if ((*y < -45.0f || *x < -34.5f || 34.5f < *x) && U8(*p) != 0) {
        return 1;
    }
    return 0;
}

/* 8C0A6FC0: makes a piece (task piece_move, from the 6DF8 maker) with its velocity from the spec's speed
   (+0x18, +0x1C, +0x20); returns it (0 when there is no room) */
void *piece_make_fly(void *spec)
{
    Uint8 *s = spec;
    Uint8 *p = piece_make(spec, 0);

    if (p != 0) {
        *(void **)(p + 0xAC) = piece_move;
        *(Float *)(p + 0x10) = *(Float *)(s + 0x18);
        *(Float *)(p + 0x14) = *(Float *)(s + 0x1C);
        *(Float *)(p + 0x18) = *(Float *)(s + 0x20);
    }
    return p;
}

/* 8C0A700C: a piece (piece_make_fly); when glow is set, its two flak (kinds 9 and 11) on the spec's side */
void *piece_make_glow(void *spec, Uint8 glow)
{
    Uint8 *s = spec;
    Uint8 *p = piece_make_fly(spec);

    if (glow != 0) {
        flak_make(p, 9, s[0x38] & 1, 0xF);
        flak_make(p, 0xB, s[0x38] & 1, 0xF);
    }
    return p;
}

/* 8C0A715C: makes a flying shot (task shot_fly_update, list 3, work 0x4C) from the spec: its side (flag 1: x +34.5
   and the speed reversed), its speed, its place (y) and its kind; its mode sets the flag at +0x44 */
void shot_fly_make(void *spec)
{
    Uint8 *s = spec;
    Uint8 *p = task_create(shot_fly_update, 0, 0x4C, 3);

    if (p != 0) {
        Uint32 side;
        Uint32 mode;

        p[1] = s[0x38];
        *(Float *)(p + 8) = *(Float *)(s + 0x18);
        p[0] = 0;
        if ((p[1] & 1) == 0) {
            *(Float *)(p + 0xC) = -34.5f;
        } else {
            *(Float *)(p + 0xC) = 34.5f;
        }
        *(Float *)(p + 0x10) = *(Float *)(s + 4);
        *(Sint32 *)(p + 0x14) = 0;
        *(Sint32 *)(p + 0x18) = 0;
        *(Sint32 *)(p + 0x1C) = 0x8000;
        *(Sint32 *)(p + 0x20) = 0;
        mode = (p[1] >> 1) & 3;
        if (mode == 1) {
            p[0x44] = 0;
        } else if (mode == 2) {
            p[0x44] = 1;
        }
        side = p[1] & 1;
        if (side == 0) {
            *(Float *)(p + 0x24) = *(Float *)(s + 0x1C);
        } else {
            *(Float *)(p + 0x24) = -*(Float *)(s + 0x1C);
        }
        *(Float *)(p + 0x28) = -0.1f;
        *(Sint32 *)(p + 0x2C) = 0;
        *(Uint16 *)(p + 4) = (Uint16)(s[0x39] << 8 | s[0x3A]);
    }
}

/* 8C0A7060: a flying shot's update: it moves on its speed; below -50 it ends. Else, while the fire bits of its
   kind allow (g_frame_run), it throws off a piece (piece_make_glow) from its place now and then, and when its
   first piece has gone (p[0] set by the first pass) it throws off five more, each one step further along */
void shot_fly_update(void *work)
{
    Uint8 *p = work;
    Float *y = (Float *)(p + 0x10);

    *y = *y + *(Float *)(p + 8);
    if (-50.0f <= *y) {
        if ((g_frame_run & *(Uint16 *)(p + 4)) == 0) {
            if (((p[1] >> 1) & 3) == 0) {
                if ((g_frame_run & (*(Uint16 *)(p + 4) + 1)) == 0) {
                    p[0x44] = 1;
                } else {
                    p[0x44] = 0;
                }
            }
            piece_make_glow(p + 0xC, p[1] & 0x80);
            if (p[0] == 0) {
                Float saved = *(Float *)(p + 0xC);
                Uint8 i = 0;

                do {
                    *(Float *)(p + 0xC) = *(Float *)(p + 0x24) * (Float)(*(Uint16 *)(p + 4) + 1) +
                                          *(Float *)(p + 0xC);
                    if (((p[1] >> 1) & 3) == 0) {
                        p[0x44] = p[0x44] ^ 1;
                    }
                    piece_make_glow(p + 0xC, p[1] & 0x80);
                    i++;
                } while (i < 5);
                *(Float *)(p + 0xC) = saved;
                p[0] = 1;
            }
        }
    } else {
        task_end(p);
    }
}

/* 8C0A7464: a spec's piece (piece_make_fly), with the flak its kind (+0x39, 1 to 9) carries on its side. Kinds 1 and 2
   also carry a flak on the other side when DAT_8c174e18 is set; kind 6 also makes the edge sparks (shot_edge_update,
   with the piece as its owner) and falls through to kind 5's flak. Returns the piece */
void *shot_flares_make(void *spec)
{
    Uint8 *s = spec;
    Uint8 *p = piece_make_fly(spec);
    Uint8 *t;

    switch (s[0x39]) {
    case 1:
        flak_make(p, 3, s[0x38] & 1, 0xF);
        flak_make(p, 4, s[0x38] & 1, 0xF);
        flak_make(p, 5, s[0x38] & 1, 0xF);
        if (DAT_8c174e18 != 0) {
            flak_make(p, 10, (s[0x38] & 1) ^ 1, 0xF);
        }
        break;
    case 2:
        flak_make(p, 6, s[0x38] & 1, 0xF);
        flak_make(p, 7, s[0x38] & 1, 0xF);
        flak_make(p, 8, s[0x38] & 1, 0xF);
        if (DAT_8c174e18 != 0) {
            flak_make(p, 10, (s[0x38] & 1) ^ 1, 0xF);
        }
        break;
    case 3:
        flak_make(p, 3, s[0x38] & 1, 0xF);
        flak_make(p, 4, s[0x38] & 1, 0xF);
        flak_make(p, 5, s[0x38] & 1, 0xF);
        break;
    case 4:
        flak_make(p, 6, s[0x38] & 1, 0xF);
        flak_make(p, 7, s[0x38] & 1, 0xF);
        flak_make(p, 8, s[0x38] & 1, 0xF);
        break;
    case 6:
        t = task_create(shot_edge_update, 0, 0, 3);
        if (t != 0) {
            *(void **)t = p;
        }
        /* falls through */
    case 5:
        flak_make(p, 9, s[0x38] & 1, 0xF);
        flak_make(p, 10, s[0x38] & 1, 0xF);
        flak_make(p, 11, s[0x38] & 1, 0xF);
        break;
    case 8:
        flak_make(p, 7, s[0x38] & 1, 0xF);
        break;
    case 9:
        flak_make(p, 4, s[0x38] & 1, 0xF);
        break;
    }
    return p;
}

/* 8C0A76DC: a falling piece: a piece (piece_make_fall's update, piece_fall) from the spec's speed; for the modes 0 and
   1 (flags & 3 below 2), and the stage setting above 1, it carries the flak of 3 to 8 on its side */
void *piece_make_fall(void *spec)
{
    Uint8 *s = spec;
    Uint8 *p = piece_make(spec, 0);

    if (p != 0) {
        *(Float *)(p + 0x10) = *(Float *)(s + 0x18);
        *(Float *)(p + 0x14) = *(Float *)(s + 0x1C);
        *(Float *)(p + 0x18) = *(Float *)(s + 0x20);
        *(void **)(p + 0xAC) = piece_fall;
        if ((s[0x38] & 3) < 2) {
            if (DAT_8c174e18 > 1) {
                flak_make(p, 3, s[0x38] & 1, 0xF);
            }
            if (DAT_8c174e18 > 1) {
                flak_make(p, 4, s[0x38] & 1, 0xF);
            }
            if (DAT_8c174e18 > 1) {
                flak_make(p, 5, s[0x38] & 1, 0xF);
            }
            if (DAT_8c174e18 > 1) {
                flak_make(p, 6, s[0x38] & 1, 0xF);
            }
            if (DAT_8c174e18 > 1) {
                flak_make(p, 7, s[0x38] & 1, 0xF);
            }
            if (DAT_8c174e18 > 1) {
                flak_make(p, 8, s[0x38] & 1, 0xF);
            }
        }
    }
    return p;
}

/* 8C0A76C0: a falling piece's update: it sinks 0.15 a frame, then moves as piece_move */
Sint32 piece_fall(void *work)
{
    Float *y = (Float *)((Uint8 *)work + 8);

    *y = *y + -0.15f;
    return piece_move(work);
}
