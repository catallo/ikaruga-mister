/* ship_pair_rise.c: the ship pair's rise (ship_pair_rise.h). Its task's update (8C0B768C) runs in states: 0 waits for
   frame 0x16 and starts the ships (ship_pair_rise_start); 1 and 2 move them (the goal's and the start's y fall, the
   velocity's and the start's z gain their steps, the ships follow, the wings' places are placed) until the pair's time
   (or frame) is past; 3 counts 0x3D frames; 4 gives the ships back: their places from the pair, charge waves, flags and
   player input cleared, play_players_q 0, the task ends. */
#include "sdk.h"
#include "task.h"
#include "player.h"
#include "player_update.h"
#include "ship_fx.h"
#include "wing_alt.h"
#include "ship_pair.h"
#include "ship_pair_rise.h"

extern Uint8 DAT_8c1e7d50;              /* 8C1E7D50: a stage flag (the pair sets bits 1 and 3) */

/* the step each ship's z (its velocity's, in the rise's state 1) and z angle (its start's, in state 2) gains a frame */
#define RISE_STEP(w, k) (*(Sint32 *)&(w)->unk_a0[4 * (k)])

/* 8C0B73F0: ship i (when on): its place is the ship's (x, y, z); its angles are the ship's (x plus 0x4000, then y and
   heading); its start is the place and its angles the start's; its goal is the table's place by i; its velocity is
   (0x4000, 0, and 0x1A000 for a ship on the right side of x 0, -0x1A000 otherwise); its step is 0x60, or -0x60 when
   x is not above 0. Its goal is the table entry by i (-2.5, -22.5, -40 or 2.5, -32.5, -40). Its ship's flags0 bit 4 is set in any case */
void ship_pair_rise_start(Uint32 i, ShipPair *w)
{
    Uint8 k = i & 0xff;
    Player *p;
    Float place[2][3] = { { -2.5f, -22.5f, -40.0f }, { 2.5f, -32.5f, -40.0f } };
    Sint32 j;

    if (w->side[k] >= 0) {
        p = ships_q[k];
        for (j = 0; j < 3; j++) {
            w->pos[k][j] = p->pos[j];
        }
        w->rot[k][0] = p->unk_80[1] + 0x4000;
        w->rot[k][1] = p->unk_80[2];
        w->rot[k][2] = p->heading;
        for (j = 0; j < 3; j++) {
            w->start[k][j] = w->pos[k][j];
        }
        for (j = 0; j < 3; j++) {
            w->goal[k][j] = place[k][j];
        }
        for (j = 0; j < 3; j++) {
            w->start_rot[k][j] = w->rot[k][j];
        }
        w->vel[k][0] = 0x4000;
        w->vel[k][1] = 0;
        if (w->pos[k][0] <= 0.0f) {
            w->vel[k][2] = -0x1A000;
        } else {
            w->vel[k][2] = 0x1A000;
        }
        if (w->pos[k][0] <= 0.0f) {
            RISE_STEP(w, k) = -0x60;
        } else {
            RISE_STEP(w, k) = 0x60;
        }
    }
    ships_q[k]->flags0 = ships_q[k]->flags0 | 4;
}

/* 8C0B75A4: ship i (when on): its start is its place; its goal is (-10 for ship 0, else 10; -12.5; 0); its start
   angles are its angles; its velocity is (0x4000, 0, and 0x20000 when its heading is above 0, else -0x20000) */
void ship_pair_rise_goal(Uint32 i, ShipPair *w)
{
    Uint8 k = i & 0xff;
    Sint32 j;

    if (w->side[k] >= 0) {
        for (j = 0; j < 3; j++) {
            w->start[k][j] = w->pos[k][j];
        }
        if (k == 0) {
            w->goal[k][0] = -10.0f;
        } else {
            w->goal[k][0] = 10.0f;
        }
        w->goal[k][1] = -12.5f;
        w->goal[k][2] = 0.0f;
        for (j = 0; j < 3; j++) {
            w->start_rot[k][j] = w->rot[k][j];
        }
        w->vel[k][0] = 0x4000;
        w->vel[k][1] = 0;
        if (w->rot[k][2] < 1) {
            w->vel[k][2] = -0x20000;
        } else {
            w->vel[k][2] = 0x20000;
        }
    }
}

/* 8C0B768C: the rise's update (the task of ship_pair_rise_create). Each frame the frame count goes up by 1 (state 3 adds
   it twice). State 0: at frame 0x16 both ships start (ship_pair_rise_start), time and frame 0, state 1. State 1: each
   ship on: its goal's y falls 0.1 and its velocity's z gains its step; ships follow (ship_pair_follow); time +0xA0; when
   the wings' place is done (wing_alt_place_all), the goals are set (ship_pair_rise_goal), time 0, state 2. State 2: each
   ship on: its start's y falls 0.1 and its start angle z gains its step; time +0x80; when placed, frame 0, state 3.
   State 3: the frame counts; past 0x3C, state 4. State 4: each ship on takes the pair's place; each ship's flags0 bits
   2, 3 and 5 cleared and its player input cleared, its move speed 0.5, its charge (charge_create) when on; play_players_q
   0; the task ends */
void ship_pair_rise(void *work)
{
    ShipPair *w = work;
    Uint16 f;
    Sint32 done;
    Sint32 j;

    switch ((Sint8)w->state) {
    case 0:
        if (w->frame == 0x16) {
            ship_pair_rise_start(0, w);
            ship_pair_rise_start(1, w);
            w->time = 0;
            w->frame = 0;
            w->state = w->state + 1;
        }
        break;
    case 1:
        if (w->side[0] >= 0) {
            w->vel[0][2] = w->vel[0][2] + RISE_STEP(w, 0);
            w->goal[0][1] = w->goal[0][1] - 0.1f;
        }
        if (w->side[1] >= 0) {
            w->vel[1][2] = w->vel[1][2] + RISE_STEP(w, 1);
            w->goal[1][1] = w->goal[1][1] - 0.1f;
        }
        ship_pair_follow(0, w);
        ship_pair_follow(1, w);
        w->time = w->time + 0xA0;
        done = wing_alt_place_all((WingAlt *)w);
        if (done != 0) {
            ship_pair_rise_goal(0, w);
            ship_pair_rise_goal(1, w);
            w->time = 0;
            w->state = w->state + 1;
        }
        break;
    case 2:
        if (w->side[0] >= 0) {
            w->start_rot[0][2] = w->start_rot[0][2] + RISE_STEP(w, 0);
            w->start[0][1] = w->start[0][1] - 0.1f;
        }
        if (w->side[1] >= 0) {
            w->start_rot[1][2] = w->start_rot[1][2] + RISE_STEP(w, 1);
            w->start[1][1] = w->start[1][1] - 0.1f;
        }
        w->time = w->time + 0x80;
        done = wing_alt_place_all((WingAlt *)w);
        if (done != 0) {
            w->frame = 0;
            w->state = w->state + 1;
        }
        break;
    case 3:
        f = (Uint16)w->frame;
        w->frame = (Sint16)(f + 1);
        if (f > 0x3C) {
            w->state = w->state + 1;
        }
        break;
    case 4:
        if (w->side[0] >= 0) {
            for (j = 0; j < 3; j++) {
                ships_q[0]->pos[j] = w->pos[0][j];
            }
            charge_create(0);
        }
        if (w->side[1] >= 0) {
            for (j = 0; j < 3; j++) {
                ships_q[1]->pos[j] = w->pos[1][j];
            }
            charge_create(1);
        }
        ships_q[0]->flags0 = ships_q[0]->flags0 & 0xFC;
        player_clear_input(0);
        ships_q[0]->move_speed = 0.5f;
        ships_q[0]->flags0 = ships_q[0]->flags0 & 0xFB;
        ships_q[0]->flags0 = ships_q[0]->flags0 & 0xF7;
        ships_q[0]->flags0 = ships_q[0]->flags0 & 0xDF;
        ships_q[1]->flags0 = ships_q[1]->flags0 & 0xFC;
        player_clear_input(1);
        ships_q[1]->move_speed = 0.5f;
        ships_q[1]->flags0 = ships_q[1]->flags0 & 0xFB;
        ships_q[1]->flags0 = ships_q[1]->flags0 & 0xF7;
        ships_q[1]->flags0 = ships_q[1]->flags0 & 0xDF;
        play_players_q = 0;
        task_end(w);
        return;
    }
    w->frame = (Sint16)(w->frame + 1);
}
