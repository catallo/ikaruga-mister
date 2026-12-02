/* ship_pull.c: the pair of ships pulled out of their places (ship_pull.h): the place that follows a ship (pull_follow), the
   flight to the goal by colour (pull_fly), the wave of each ship at its frames (pull_event), the two goals out (pull_out_a,
   pull_out_b), the start from a ship (pull_start), and the task's make (pull_make). */
#include "sdk.h"
#include "task.h"
#include "player_update.h"
#include "script.h"
#include "score.h"
#include "player.h"
#include "ship_pair_rise.h"
#include "sound.h"
#include "ship_fx.h"
#include "spread_ship.h"
#include "ship_pull.h"

extern Float DAT_8c0f6d34[3];                       /* 8C0F6D34: the point the update turns to each ship's place (the path's point) */
extern void FUN_8c0c0964(void *work);               /* 8C0C0964: its draw (not named here) */
extern Wave *FUN_8c0c0b34(Uint32 colour, Float *pos, Sint32 *rot);  /* 8C0C0B34: a wave of 31 segments at a place (not named here) */
extern void FUN_8c0c0be4(Uint32 colour, Float *pos, Sint32 *rot);   /* 8C0C0BE4: the other wave's make (not named here) */

/* the tables (data): the goal and velocity of a side (0 or 1), 3 each; and of a ship k (the ship's place's goal and velocity) */
Float pull_fly_goal[6] = { 0.0f, -17.6f, -60.0f, 26.5f, -11.5f, -37.0f };         /* 8C0F6D04 */
Sint32 pull_fly_vel[6] = { 0x10E80, 0, -0x20800, 0x10E80, 0, 0x20800 };            /* 8C0F6D1C */
Float pull_start_goal[6] = { -22.5f, -16.5f, -10.0f, 13.5f, -18.4f, 0.0f };       /* 8C0F6D40 */
Sint32 pull_start_vel[6] = { 0x3000, 0, 0xB000, 0x3000, 0, -0xB000 };             /* 8C0F6D58 */

/* 8C0C0F08: ship k's place follows the ship while the ship's move speed (+0x3C) is above 0: while side k is on and the
   speed is above 0, the ship's place (+0x60) is copied to the place it moves from, and the speed is down 0.025 a frame,
   to 0 */
void pull_follow(Uint32 k, PullWork *w)
{
    Player *s;

    k &= 0xFF;
    if (w->side[k] >= 0) {
        s = ships_q[k];
        if (s->move_speed > 0.0f) {
            w->cur[k][0] = s->pos[0];
            w->cur[k][1] = s->pos[1];
            w->cur[k][2] = s->pos[2];
            s->move_speed = s->move_speed - 0.025f;
            if (s->move_speed <= 0.0f) {
                s->move_speed = 0.0f;
            }
        }
    }
}

/* 8C0C0F84: ship k (when on) flies: the place it moves from is its place, the angles it moves with are its angles, its goal
   and its velocity are from the tables by its colour (side), and the state of each of its two flares goes up by one */
void pull_fly(Uint32 k, PullWork *w)
{
    Sint32 side;
    Sint32 j;

    k &= 0xFF;
    if (w->side[k] >= 0) {
        side = w->side[k];
        for (j = 0; j < 3; j++) {
            w->cur[k][j] = w->pos[k][j];
        }
        for (j = 0; j < 3; j++) {
            w->goal[k][j] = pull_fly_goal[side * 3 + j];
        }
        for (j = 0; j < 3; j++) {
            w->cur_rot[k][j] = w->rot[k][j];
        }
        for (j = 0; j < 3; j++) {
            w->vel[k][j] = pull_fly_vel[side * 3 + j];
        }
        w->flare_a[k]->state = w->flare_a[k]->state + 1;
        w->flare_b[k]->state = w->flare_b[k]->state + 1;
    }
}

/* 8C0C1128: ship k's wave: at frame 8 (colour 0) or 38 (colour 1) a wave is made at its point on the path, its colour 4 when
   the ship's colour (+6) is not 0 (else 0); at frame 40 or 62 that wave ends, both flares of ship k go on a state, and a sound plays
   (snd_midi_play 0x11) */
void pull_event(Uint32 k, PullWork *w)
{
    Sint32 side;
    Sint32 on;
    Sint32 at;
    Uint32 colour;
    Sint32 rot[3];

    k &= 0xFF;
    side = w->side[k];
    if (side >= 0) {
        at = side == 0 ? 0 : 30;
        if (w->frame == (Sint16)(at + 8)) {
            rot[0] = 0;
            rot[1] = 0;
            rot[2] = 0;
            colour = 0;
            if (ships_q[k]->side != 0) {
                colour = 4;
            }
            w->wave[k] = FUN_8c0c0b34(colour, (Float *)&w->pt[k], rot);
        } else if (w->frame == (Sint16)(at + 0x20)) {
            rot[0] = 0;
            rot[1] = 0;
            rot[2] = 0;
            colour = 0;
            if (ships_q[k]->side != 0) {
                colour = 4;
            }
            FUN_8c0c0be4(colour, (Float *)&w->pt[k], rot);
            task_end(w->wave[k]);
            w->flare_a[k]->state = w->flare_a[k]->state + 1;
            w->flare_b[k]->state = w->flare_b[k]->state + 1;
            snd_midi_play(0, 0x11);
        }
    }
}

/* 8C0C1250: ship k (when on) leaves: its place is copied to the place it moves from, its goal is (10 on x for ship 1,
   -10 for ship 0; -20 on y; 0 on z), its angles are its angles, and its velocity is (1.25, 0, -2 for colour 0, else 2) */
void pull_out_a(Uint32 k, PullWork *w)
{
    Sint32 j;
    Sint32 vz;

    k &= 0xFF;
    if (w->side[k] >= 0) {
        for (j = 0; j < 3; j++) {
            w->cur[k][j] = w->pos[k][j];
        }
        if (k == 0) {
            w->goal[k][0] = -10.0f;
        } else {
            w->goal[k][0] = 10.0f;
        }
        w->goal[k][1] = -20.0f;
        w->goal[k][2] = 0.0f;
        for (j = 0; j < 3; j++) {
            w->cur_rot[k][j] = w->rot[k][j];
        }
        vz = 0x20000;
        if (w->side[k] == 0) {
            vz = -0x20000;
        }
        w->vel[k][0] = 0x14000;
        w->vel[k][1] = 0;
        w->vel[k][2] = vz;
    }
}

/* 8C0C1A24: ship k (when on) leaves: its place is copied to the place it moves from, its goal is (16.5 on x for ship 1,
   -16.5 for ship 0; -20 on y; 0 on z), its angles are its angles, and its velocity is (0.25, 0, -1 for ship 1, else 1) */
void pull_out_b(Uint32 k, PullWork *w)
{
    Sint32 j;
    Sint32 vz;

    k &= 0xFF;
    if (w->side[k] >= 0) {
        for (j = 0; j < 3; j++) {
            w->cur[k][j] = w->pos[k][j];
        }
        if (k != 0) {
            w->goal[k][0] = 16.5f;
        } else {
            w->goal[k][0] = -16.5f;
        }
        w->goal[k][1] = -20.0f;
        w->goal[k][2] = 0.0f;
        for (j = 0; j < 3; j++) {
            w->cur_rot[k][j] = w->rot[k][j];
        }
        vz = 0x10000;
        if (k != 0) {
            vz = -0x10000;
        }
        w->vel[k][0] = 0x4000;
        w->vel[k][1] = 0;
        w->vel[k][2] = vz;
    }
}

/* 8C0C1340: the pair's update, a state machine (frame counts the calls in a state; spread_ship_step, with the pair's time, says
   when a state ends): 0 waits for frame 22 and sets the ships up (spread_ship_setup, time 0); 1 pushes the ships' velocities
   by 0x80 in x and follows them (pull_follow) while time goes up 0x80, then pull_fly; 2 raises the rate by 0.005 and moves
   each ship's place from (y down by the rate, z up by half of it) and its angle x by 0x80, with the waves (pull_event),
   then pull_out_a; 3 time up 0x90; 4 puts each ship at its place (a charge made), frees them (the flags, the input, the move
   speed 0.5) and ends the task (play_players_q 0). Every state but 4 then turns the path's point by each ship's place and
   angles to its point (pt), and counts a frame */
void pull_update(void *work)
{
    PullWork *w = work;
    Float pt[3];

    switch (w->state) {
    case 0:
        if ((Uint16)w->frame == 22) {
            spread_ship_setup(0, (SpreadShip *)w);
            spread_ship_setup(1, (SpreadShip *)w);
            w->time = 0;
            w->frame = 0;
            w->state = w->state + 1;
        }
        break;
    case 1:
        if (w->side[0] >= 0) {
            w->vel[0][0] = w->vel[0][0] + 0x80;
        }
        if (w->side[1] >= 0) {
            w->vel[1][0] = w->vel[1][0] + 0x80;
        }
        pull_follow(0, w);
        pull_follow(1, w);
        w->time = w->time + 0x80;
        if (spread_ship_step((SpreadShip *)w) != 0) {
            pull_fly(0, w);
            pull_fly(1, w);
            w->time = 0;
            w->rate = 0.0f;
            w->frame = 0;
            w->state = w->state + 1;
        }
        break;
    case 2:
        w->rate = w->rate + 0.005f;
        if (w->side[0] >= 0) {
            w->cur[0][1] = w->cur[0][1] - w->rate;
            w->cur[0][2] = w->rate * 0.5f + w->cur[0][2];
            w->cur_rot[0][0] = w->cur_rot[0][0] + 0x80;
        }
        if (w->side[1] >= 0) {
            w->cur[1][1] = w->cur[1][1] - w->rate;
            w->cur[1][2] = w->rate * 0.5f + w->cur[1][2];
            w->cur_rot[1][0] = w->cur_rot[1][0] + 0x80;
        }
        w->time = w->time + 0x80;
        pull_event(0, w);
        pull_event(1, w);
        if (spread_ship_step((SpreadShip *)w) != 0) {
            pull_out_a(0, w);
            pull_out_a(1, w);
            w->frame = 0;
            w->time = 0;
            w->state = w->state + 1;
        }
        break;
    case 3:
        w->time = w->time + 0x90;
        if (spread_ship_step((SpreadShip *)w) != 0) {
            w->state = w->state + 1;
        }
        break;
    case 4:
        if (w->side[0] >= 0) {
            ships_q[0]->pos[0] = w->pos[0][0];
            ships_q[0]->pos[1] = w->pos[0][1];
            ships_q[0]->pos[2] = w->pos[0][2];
            charge_create(0);
        }
        if (w->side[1] >= 0) {
            ships_q[1]->pos[0] = w->pos[1][0];
            ships_q[1]->pos[1] = w->pos[1][1];
            ships_q[1]->pos[2] = w->pos[1][2];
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
    pt[0] = DAT_8c0f6d34[0];
    pt[1] = DAT_8c0f6d34[1];
    pt[2] = DAT_8c0f6d34[2];
    if (w->side[0] >= 0) {
        njPushMatrixEx();
        njTranslateEx((NJS_VECTOR *)w->pos[0]);
        njRotateX(0, w->rot[0][0]);
        njRotateY(0, w->rot[0][1]);
        njRotateZ(0, w->rot[0][2]);
        njCalcPointEx((NJS_VECTOR *)pt, (NJS_VECTOR *)&w->pt[0]);
        njPopMatrixEx();
    }
    if (w->side[1] >= 0) {
        njPushMatrixEx();
        njTranslateEx((NJS_VECTOR *)w->pos[1]);
        njRotateX(0, w->rot[1][0]);
        njRotateY(0, w->rot[1][1]);
        njRotateZ(0, w->rot[1][2]);
        njCalcPointEx((NJS_VECTOR *)pt, (NJS_VECTOR *)&w->pt[1]);
        njPopMatrixEx();
    }
    w->frame = w->frame + 1;
}

/* 8C0C1884: ship k (when on) starts from the ship: its place and its angles (the ship's, plus 0x4000 on x) are copied, and
   the place it moves from is its place; its goal and velocity are from the tables by k. In any case the ship is not drawn */
void pull_start(Uint32 k, PullWork *w)
{
    Player *s;
    Sint32 j;

    k &= 0xFF;
    if (w->side[k] >= 0) {
        s = ships_q[k];
        w->pos[k][0] = s->pos[0];
        w->pos[k][1] = s->pos[1];
        w->pos[k][2] = s->pos[2];
        w->cur[k][0] = w->pos[k][0];
        w->cur[k][1] = w->pos[k][1];
        w->cur[k][2] = w->pos[k][2];
        w->rot[k][0] = s->unk_80[1] + 0x4000;
        w->rot[k][1] = s->unk_80[2];
        w->rot[k][2] = s->heading;
        for (j = 0; j < 3; j++) {
            w->goal[k][j] = pull_start_goal[k * 3 + j];
        }
        w->cur_rot[k][0] = w->rot[k][0];
        w->cur_rot[k][1] = w->rot[k][1];
        w->cur_rot[k][2] = w->rot[k][2];
        for (j = 0; j < 3; j++) {
            w->vel[k][j] = pull_start_vel[k * 3 + j];
        }
    }
    s = ships_q[k];
    s->flags0 = s->flags0 | 4;
}

/* 8C0C174C: makes the pair's task (update pull_update, draw FUN_8c0c0964, list 2, work 0x150): its state 0, its frame 0;
   its sides: with play mode 3 (both play) side 0 is 1 and side 1 is 0 when score 0 is below score 1, else the reverse;
   otherwise the sides are off (-1), and 0 for each player in play. Its flares are none. Both ships get flags0 bits 0x02, 0x08 and 0x20; both players' direction bytes lose bits 0x70;
   the stage's flags 6 get 0x0A; play_players_q is 3 */
void pull_make(void)
{
    PullWork *w = task_create(pull_update, FUN_8c0c0964, 0x150, 2);

    if (w != 0) {
        w->state = 0;
        w->frame = 0;
        if (play_mode == 3) {
            if (score_total[0] < score_total[1]) {
                w->side[0] = 1;
                w->side[1] = 0;
            } else {
                w->side[0] = 0;
                w->side[1] = 1;
            }
        } else {
            w->side[0] = -1;
            w->side[1] = -1;
            if ((play_mode & 1) != 0) {
                w->side[0] = 0;
            }
            if ((play_mode & 2) != 0) {
                w->side[1] = 0;
            }
        }
        w->flare_a[0] = 0;
        w->flare_a[1] = 0;
    }
    ships_q[0]->flags0 = ships_q[0]->flags0 | 2;
    player_dir_q[0] = player_dir_q[0] & 0x8F;
    player_dir_q[1] = player_dir_q[1] & 0x8F;
    ships_q[0]->flags0 = ships_q[0]->flags0 | 8;
    ships_q[0]->flags0 = ships_q[0]->flags0 | 0x20;
    ships_q[1]->flags0 = ships_q[1]->flags0 | 2;
    player_dir_q[2] = player_dir_q[2] & 0x8F;
    player_dir_q[3] = player_dir_q[3] & 0x8F;
    ships_q[1]->flags0 = ships_q[1]->flags0 | 8;
    ships_q[1]->flags0 = ships_q[1]->flags0 | 0x20;
    play_players_q = 3;
    stage_state_q.flags[6] = stage_state_q.flags[6] | 0x0A;
}
