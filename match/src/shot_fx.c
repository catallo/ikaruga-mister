/* shot_fx.c: the shot's side slots, the start of the shot task, and the hit markers: a marker is a task on list 3
   (work 0x14, hit_marker_update, hit_marker_draw) that is drawn at its place in the owner's matrix and makes the
   owner's hit object in view (hit_list_add), and ends with its owner. */
#include "sdk.h"
#include "task.h"
#include "collide.h"
#include "ikmath.h"
#include "script.h"
#include "motion.h"

extern Uint8 player_dir_q[];                        /* 8C1E7E84: each player's direction byte */
extern Uint8 *ships_q[2];                          /* 8C1E7E88: the two ships' work */
extern Uint8 play_mode;                             /* 8C174E4C: the players in play (3: two players, the score decides) */
extern Uint8 play_players_q;                        /* 8C174E50 */
extern Uint32 score_total[2];                       /* 8C1E7D8C: stage_state_q +0x68 (score_total) */
extern void FUN_8c0a602c(void *work);              /* 8C0A602C: the shot's task update (not named here) */
extern void FUN_8c0a5748(void *work);               /* 8C0A5748: its draw (not named here) */

/* 8C0A5F64: a side's (0 or 1) shot slot in a ship's work: when the slot's flag (+0x10 + side) is not negative, its
   place (+0x14, from +0x78) and its last place (+0x44, from +0x90) are copied, its speed is -6.25 on side 0 and
   6.25 on side 1, and its other values (+0x30, +0x34, +0x5C, +0x60, +0x64) are zeroed */
void shot_side_reset(Uint32 side, Uint8 *s)
{
    Uint32 o;
    Float v;

    side &= 0xFF;
    if (((Sint8 *)s)[0x10 + side] >= 0) {
        o = side * 12;
        *(Uint32 *)(s + 0x14 + o) = *(Uint32 *)(s + 0x78 + o);
        *(Uint32 *)(s + 0x18 + o) = *(Uint32 *)(s + 0x7C + o);
        *(Uint32 *)(s + 0x1C + o) = *(Uint32 *)(s + 0x80 + o);
        *(Uint32 *)(s + 0x44 + o) = *(Uint32 *)(s + 0x90 + o);
        *(Uint32 *)(s + 0x48 + o) = *(Uint32 *)(s + 0x94 + o);
        *(Uint32 *)(s + 0x4C + o) = *(Uint32 *)(s + 0x98 + o);
        if (side == 0) {
            v = -6.25f;
        } else {
            v = 6.25f;
        }
        *(Float *)(s + 0x2C + o) = v;
        *(Uint32 *)(s + 0x30 + o) = 0;
        *(Uint32 *)(s + 0x34 + o) = 0;
        *(Uint32 *)(s + 0x5C + o) = 0;
        *(Uint32 *)(s + 0x60 + o) = 0;
        *(Uint32 *)(s + 0x64 + o) = 0;
    }
}

/* 8C0A6744: starts the shot task (FUN_8c0a602c, draw FUN_8c0a5748, work 0x15C, list 2) and sets its two side flags
   (+0x10, +0x11): with play mode 3 the side of the lower score is set (1 for the player with the higher score);
   otherwise both are off (-1), and each is 0 when its player is in play (bits 0 and 1). Then the ships' flags
   (bits 1, 3 and 5 of each ship, and the two players' direction bits) and play_players_q is set to 3 */
void shot_task_start(void)
{
    Uint8 *t;

    t = task_create(FUN_8c0a602c, FUN_8c0a5748, 0x15c, 2);
    if (t != 0) {
        t[0] = 0;
        t[1] = 0;
        *(Uint16 *)(t + 4) = 0;
        *(Uint16 *)(t + 2) = 0;
        *(Uint32 *)(t + 8) = 0;
        *(Uint32 *)(t + 12) = 0;
        if (play_mode == 3) {
            if (score_total[0] < score_total[1]) {
                t[16] = 1;
                t[17] = 0;
            } else {
                t[16] = 0;
                t[17] = 1;
            }
        } else {
            t[16] = 0xFF;
            t[17] = 0xFF;
            if ((play_mode & 1) != 0) {
                t[16] = 0;
            }
            if ((play_mode & 2) != 0) {
                t[17] = 0;
            }
        }
    }
    *ships_q[0] |= 2;
    player_dir_q[0] &= 0x8F;
    player_dir_q[1] &= 0x8F;
    *ships_q[0] |= 8;
    *ships_q[0] |= 0x20;
    *ships_q[1] |= 2;
    player_dir_q[2] &= 0x8F;
    player_dir_q[3] &= 0x8F;
    *ships_q[1] |= 8;
    *ships_q[1] |= 0x20;
    *((Uint8 *)&stage_state_q + 0x2C) |= 10;
    play_players_q = 3;
}

/* 8C0A68D0: a hit marker's update: ends the marker when its owner's task (the work at +0) has ended */
void hit_marker_update(void *work)
{
    Uint8 *w = work;

    if (((Uint8 *)*(void **)w)[-0x17] != 0) {
        task_end(work);
    }
}

/* 8C0A6888: a hit marker's draw: its matrix (+4) set as the current one, and when the value at +0x10 is above the
   float at **(+0xC), its hit object (+8) is put in side 3's hit list; the matrix is then popped */
void hit_marker_draw(void *work)
{
    Uint8 *w = work;

    njPushMatrixEx();
    njSetMatrix(0, *(void **)(w + 4));
    if (**(Float **)(w + 0xC) < *(Float *)(w + 0x10)) {
        hit_list_add(3, *(HitObj **)(w + 8));
    }
    njPopMatrixEx();
}

/* 8C0A68F0: makes a hit marker (task hit_marker_update, draw hit_marker_draw, work 0x14, list 3) with its four
   words (the owner's work, then three pointers or values) and its float at +0x10; it does nothing if there is no room */
void hit_marker_make(void *owner, void *a, void *b, void *c, Float f)
{
    Uint8 *w;

    w = task_create(hit_marker_update, hit_marker_draw, 0x14, 3);
    if (w != 0) {
        *(void **)(w + 0) = owner;
        *(void **)(w + 4) = a;
        *(void **)(w + 8) = b;
        *(void **)(w + 12) = c;
        *(Float *)(w + 16) = f;
    }
}

extern Sint32 obj_model_draw_motion(Float frame, Uint32 flags, Uint32 id, void *o, Sint32 motion);   /* 8C090118 */

/* 8C0A6BF8: a shot part's draw: at its place (+4, +8, and +0xC less the camera's distance) with its angles (+0x20,
   +0x1C), its matrix is kept (+0xB0) and its object is drawn with its motion at the frame (+0xA4) and id (+0xA8):
   the result is kept in the work's first byte */
void shot_part_draw(void *work)
{
    Uint8 *w = work;

    njPushMatrixEx();
    njTranslate(0, *(Float *)(w + 4), *(Float *)(w + 8), *(Float *)(w + 0xC) - (Float)DAT_8c1e7e90->dist);
    njRotateX(0, 0x4000);
    njRotateY(0, *(Sint32 *)(w + 0x20));
    njRotateX(0, *(Sint32 *)(w + 0x1C));
    njGetMatrix((Float (*)[16])(w + 0xB0));
    *w = (Uint8)obj_model_draw_motion(*(Float *)(w + 0xA4), 0x8000001, *(Uint32 *)(w + 0xA8), w + 0x28, 0);
    njPopMatrixEx();
}

extern void piece_burst(Float spread, void *obj, void *pos, Sint32 n, Float reach, Float speed);     /* 8C0901B4 (spray.c)/* in the definition's order: on the SH-4 the floats travel apart, so the order did not show; natively it does */
extern void bullet_burst_b(void *pos, void *vel, Sint32 count, Float a, Float size);     /* 8C08BE38 */
extern void area_rotate(void *a, void *src, Sint32 angle);                               /* 8C08B020 */
extern void area_add(void *pos, void *a);                                                /* 8C08B0A4 */
extern void snd_shot_play(void *pos, Sint32 id);                                        /* 8C07E1B0 */
extern void stage_bar_set(void *ev);                                                     /* 8C08FF98 */
extern Float DAT_8c0e86c8[];                                                             /* 8C0E86C8: the shot part's area points */

/* 8C0A6CA4: a shot part's update (its task's update, set by 8C0A6DF8). A part of model 0x30003 whose word at +0x30
   is 0 (after its stage bar is set) bursts: pieces and a bullet burst at its place, a chain of its colour (the bit
   at +0x2B and the colour at +0x2A), its height up by 5, the sound 0x114, and it ends. Otherwise its step (+0xAC)
   runs: when it answers 0, a part below height 40 is moved by its area, and its motion steps; else it ends */
void shot_part_update(void *work)
{
    Uint8 *w = work;

    if (*(Sint32 *)(w + 0xA8) == 0x30003 && (stage_bar_set(w + 0x28), *(Uint16 *)(w + 0x30) == 0)) {
        piece_burst(2.0f, w + 0x28, w + 4, 10, 0.75f, 0.125f);
        chain_add((w[0x2B] & 8) != 0, w[0x2A] & 3, (NJS_POINT3 *)(w + 4));
        *(Float *)(w + 0xC) = *(Float *)(w + 0xC) + 5.0f;
        bullet_burst_b(w + 4, w + 0x10, 3, 0.625f, 0.525f);
        snd_shot_play(w + 4, 0x114);
        task_end(w);
    } else {
        Sint32 (*step)(void *) = *(Sint32 (**)(void *))(w + 0xAC);

        if (step(w) == 0) {
            if (*(Float *)(w + 8) < 40.0f) {
                area_rotate(w + 0x88, DAT_8c0e86c8, *(Sint32 *)(w + 0x20));
                area_add(w + 4, w + 0x88);
            }
            motion_step(1, 0x30003, 0, (Float *)(w + 0xA4), 1.0f);
        } else {
            task_end(w);
        }
    }
}
