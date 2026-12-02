/* ship_pair.c: the pair of ships' opening (ship_pair.h). The update (8C0B6D64) calls these for each ship i: its flares
   (ship_pair_flares), its start from the ship or from the tables (ship_pair_start, ship_pair_return), its start
   following the ship as the ship slows (ship_pair_follow), its launch (ship_pair_launch), its charge, burst and sound
   at the frames (ship_pair_frame), and its point on the stage's path (ship_pair_point). */
#include "sdk.h"
#include "task.h"
#include "player_update.h"
#include "script.h"
#include "sound.h"
#include "wave_fx.h"
#include "flare_fx.h"
#include "ship_pair.h"
#include "ship_pair_rise.h"
#include "ship_fx.h"
#include "player.h"
#include "tween.h"
#include "wing_alt.h"

extern Wave *FUN_8c0b63fc(Uint32 colour, NJS_POINT3 *pos, Sint32 *rot);  /* 8C0B63FC: the charge wave (not named yet) */
extern void FUN_8c0b64b4(Uint32 colour, NJS_POINT3 *pos, Sint32 *rot);   /* 8C0B64B4: the burst wave (not named yet) */

/* 8C0B6578: ship i (when on) gets its two flares at its matrix: flags i << 7, and the same with bit 0 (hold 0, glow 0) */
void ship_pair_flares(Uint32 i, ShipPair *w)
{
    Uint8 k = i & 0xff;

    if (w->side[k] >= 0) {
        w->flare_a[k] = flare_create(0.0f, w, w->matrix[k], k << 7, 0);
        w->flare_b[k] = flare_create(0.0f, w, w->matrix[k], (k << 7) | 1, 0);
    }
}

/* 8C0B65FC: ship i (when on) starts from the ship: its place is copied, its angles are the ship's (x plus 0x4000),
   its start is that place and its angles the start's; its goal and its velocity come from the tables by colour. The
   ship's flags0 bit 4 is set in any case */
void ship_pair_start(Uint32 i, ShipPair *w)
{
    Uint8 k = i & 0xff;
    Player *p = ships_q[k];
    Float place[2][3] = { { 11.0f, -10.0f, 5.0f }, { 18.5f, -17.5f, -5.0f } };
    Sint32 vel[2][3] = { { 0x5000, 0, -0xF000 }, { 0x5000, 0, 0x11000 } };
    Sint32 c;
    Sint32 j;

    if (w->side[k] >= 0) {
        c = w->side[k];
        for (j = 0; j < 3; j++) {
            w->pos[k][j] = p->pos[j];
            w->start[k][j] = w->pos[k][j];
        }
        w->rot[k][0] = p->unk_80[1] + 0x4000;
        w->rot[k][1] = p->unk_80[2];
        w->rot[k][2] = p->heading;
        for (j = 0; j < 3; j++) {
            w->goal[k][j] = place[c][j];
            w->start_rot[k][j] = w->rot[k][j];
            w->vel[k][j] = vel[c][j];
        }
    }
    p->flags0 = p->flags0 | 4;
}

/* 8C0B67DC: ship i (when on, and its ship has a move speed above 0) starts at the ship's place; the ship's move speed
   falls by 0.025 a frame, to 0 */
void ship_pair_follow(Uint32 i, ShipPair *w)
{
    Uint8 k = i & 0xff;
    Player *p;
    Sint32 j;

    if (w->side[k] >= 0) {
        p = ships_q[k];
        if (p->move_speed > 0.0f) {
            for (j = 0; j < 3; j++) {
                w->start[k][j] = p->pos[j];
            }
            p->move_speed = p->move_speed - 0.025f;
            if (p->move_speed <= 0.0f) {
                p->move_speed = 0.0f;
            }
        }
    }
}

/* 8C0B6858: ship i (when on) starts at its place with its angles; its goal comes from the table of goals by colour
   and its velocity from the table of velocities by colour */
void ship_pair_return(Uint32 i, ShipPair *w)
{
    Uint8 k = i & 0xff;
    Float goal[2][3] = { { -10.0f, 10.0f, -30.0f }, { 10.0f, 7.5f, -30.0f } };
    Sint32 vel[2][3] = { { 0x14000, 0, -0x12000 }, { 0x14000, 0, 0x12000 } };
    Sint32 c;
    Sint32 j;

    if (w->side[k] >= 0) {
        c = w->side[k];
        for (j = 0; j < 3; j++) {
            w->start[k][j] = w->pos[k][j];
        }
        for (j = 0; j < 3; j++) {
            w->goal[k][j] = goal[c][j];
            w->start_rot[k][j] = w->rot[k][j];
            w->vel[k][j] = vel[c][j];
        }
    }
}

/* 8C0B69BC: ship i's frame (when on): at the colour's frame (0x78 for colour 0, 0x96 for 1) both flares' states go up;
   at 8 after it the charge wave is made (at its point, the colour 4 when the ship's colour is 1, the angles 0x4800);
   at 0x20 after it the burst is made, the charge wave ended, both flares' states up, the burst set, and sound 0x11 */
void ship_pair_frame(Uint32 i, ShipPair *w)
{
    Uint8 k = i & 0xff;
    Sint8 side = w->side[k];
    Sint16 at;
    Uint32 colour;
    Sint32 rot[3];

    if (side >= 0) {
        at = (side == 0) ? 0x78 : 0x96;
        if (w->frame == at) {
            w->flare_a[k]->state = w->flare_a[k]->state + 1;
            w->flare_b[k]->state = w->flare_b[k]->state + 1;
        }
        if (w->frame == at + 8) {
            rot[0] = 0x4800;
            rot[1] = 0;
            rot[2] = 0;
            colour = 0;
            if (ships_q[k]->side != 0) {
                colour = 4;
            }
            w->wave[k] = FUN_8c0b63fc(colour, &w->pt[k], rot);
        } else if (w->frame == at + 0x20) {
            rot[0] = 0x3e00;
            rot[1] = 0;
            rot[2] = 0;
            colour = 0;
            if (ships_q[k]->side != 0) {
                colour = 4;
            }
            FUN_8c0b64b4(colour, &w->pt[k], rot);
            task_end(w->wave[k]);
            w->flare_a[k]->state = w->flare_a[k]->state + 1;
            w->flare_b[k]->state = w->flare_b[k]->state + 1;
            w->burst[k] = 1;
            snd_midi_play(0, 0x11);
        }
    }
}

/* 8C0B6B48: ship i (when on) starts at its place with its angles; its goal is (-10 for ship 0, else 10, -20, 0); its
   velocity is (1.25, 0, -3 for colour 0, else 3) */
void ship_pair_launch(Uint32 i, ShipPair *w)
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
        w->goal[k][1] = -20.0f;
        w->goal[k][2] = 0.0f;
        for (j = 0; j < 3; j++) {
            w->start_rot[k][j] = w->rot[k][j];
        }
        w->vel[k][0] = 0x14000;
        w->vel[k][1] = 0;
        if (w->side[k] == 0) {
            w->vel[k][2] = -0x30000;
        } else {
            w->vel[k][2] = 0x30000;
        }
    }
}

/* 8C0B6C38: ship i (when on): the point (0, 0, 1) is taken through the stage's path (its place, then its angles), then
   through the ship's own place (x, z, -y) and its angles (x less 0x4000), into the ship's point */
void ship_pair_point(Uint32 i, ShipPair *w)
{
    Uint8 k = i & 0xff;
    NJS_POINT3 point = { 0.0f, 0.0f, 1.0f };

    if (w->side[k] >= 0) {
        njPushMatrixEx();
        njTranslateEx(&stage_state_q.path_pos);
        njRotateY(0, stage_state_q.path_ang[1]);
        njRotateX(0, stage_state_q.path_ang[0]);
        njRotateZ(0, -stage_state_q.path_extra);
        njRotateY(0, stage_state_q.path_ang[2]);
        njTranslate(0, w->pos[k][0], w->pos[k][2], -w->pos[k][1]);
        njRotateX(0, w->rot[k][0] + -0x4000);
        njRotateY(0, w->rot[k][1]);
        njRotateZ(0, w->rot[k][2]);
        njCalcPointEx(&point, &w->pt[k]);
        njPopMatrixEx();
    }
}

/* 8C0B6D64: the pair of ships' opening, a task's update; states: 0 waits for frame 0x16, starts both ships and the camera's
   tweens (its angle z to -2000, its place x to 8 then 0, y to -10 then 0); 1 follows the ships, flares at time 0x3000,
   until the wings are placed, then the ships return and it counts again; 2 the rise (rate up to 0.5, count up to 0xC0,
   each ship's start moves by the rate, in y and z; its start angle by the count), frames, until placed, then the launch; 3 the
   start angles' z moves by 0x180 a frame by colour, until placed; 4 gives the ships back (places, camera on, flags,
   input cleared, move speed 0.5, charge when on), play_players_q 0, the task ends. After states 0 to 3 the ships' points
   are made and the frame counts */
void FUN_8c0b6d64(void *work)
{
    ShipPair *w = work;
    Sint32 j;
    Sint32 k;
    Sint32 done;

    switch ((Sint8)w->state) {
    case 0:
        if (w->frame == 0x16) {
            DAT_8c1e7e90->on = 0;
            ship_pair_start(0, w);
            ship_pair_start(1, w);
            tween_int_start(0x80, &stage_state_q.flags[14], &stage_state_q.cam_ang_add[2], -2000, 300);
            tween_float_start(8.0f, 0x80, &stage_state_q.flags[9], &stage_state_q.cam_pos_add[0], 250);
            tween_float_start(0.0f, 0x80, &stage_state_q.flags[9], &stage_state_q.cam_pos_add[0], 300);
            tween_float_start(-10.0f, 0x80, &stage_state_q.flags[10], &stage_state_q.cam_pos_add[1], 300);
            tween_float_start(0.0f, 0x80, &stage_state_q.flags[10], &stage_state_q.cam_pos_add[1], 250);
            w->time = 0;
            w->frame = 0;
            w->state = w->state + 1;
        }
        break;
    case 1:
        ship_pair_follow(0, w);
        ship_pair_follow(1, w);
        w->time = w->time + 0x80;
        if (w->time == 0x3000) {
            ship_pair_flares(0, w);
            ship_pair_flares(1, w);
        }
        done = wing_alt_place_all((WingAlt *)w);
        if (done != 0) {
            tween_int_start(0x80, &stage_state_q.flags[14], &stage_state_q.cam_ang_add[2], 0, 300);
            ship_pair_return(0, w);
            ship_pair_return(1, w);
            w->time = 0;
            w->rate = 0.0f;
            w->count = 0;
            w->frame = 0;
            w->state = w->state + 1;
        }
        break;
    case 2:
        if (w->rate < 0.5f) {
            w->rate = w->rate + 0.005f;
        }
        if (w->count < 0xC0) {
            w->count = w->count + 1;
        }
        for (k = 0; k < 2; k++) {
            if (w->side[k] >= 0) {
                if (w->side[k] == 0) {
                    w->start[k][1] = w->start[k][1] - w->rate * 1.25f;
                    w->start[k][2] = w->rate * 2.0f + w->start[k][2];
                    w->start_rot[k][0] = w->start_rot[k][0] + w->count;
                    if (w->burst[k] != 0) {
                        w->vel[k][2] = w->vel[k][2] + -0x180;
                    }
                } else {
                    w->start[k][1] = w->start[k][1] - w->rate * 2.0f;
                    w->start[k][2] = w->rate * 1.5f + w->start[k][2];
                    w->start_rot[k][0] = w->start_rot[k][0] + w->count;
                    if (w->burst[k] != 0) {
                        w->vel[k][2] = w->vel[k][2] - -0x180;
                    }
                }
            }
        }
        w->time = w->time + 0x80;
        ship_pair_frame(0, w);
        ship_pair_frame(1, w);
        done = wing_alt_place_all((WingAlt *)w);
        if (done != 0) {
            ship_pair_launch(0, w);
            ship_pair_launch(1, w);
            w->frame = 0;
            w->time = 0;
            w->state = w->state + 1;
        }
        break;
    case 3:
        for (k = 0; k < 2; k++) {
            if (w->side[k] >= 0) {
                if (w->side[k] == 0) {
                    w->start_rot[k][2] = w->start_rot[k][2] + -0x180;
                } else {
                    w->start_rot[k][2] = w->start_rot[k][2] - -0x180;
                }
            }
        }
        w->time = w->time + 0x100;
        done = wing_alt_place_all((WingAlt *)w);
        if (done != 0) {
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
        DAT_8c1e7e90->on = 1;
        ships_q[0]->flags0 = ships_q[0]->flags0 & 0xFC;
        player_clear_input(0);
        ships_q[0]->move_speed = 0.5f;
        ships_q[0]->flags0 = ships_q[0]->flags0 & 0xFB;
        ships_q[0]->flags0 = ships_q[0]->flags0 & 0xF7;
        ships_q[0]->flags0 = ships_q[0]->flags0 & 0xDF;
        ships_q[1]->flags0 = (ships_q[1]->flags0 >> 2) << 2;
        player_clear_input(1);
        ships_q[1]->move_speed = 0.5f;
        ships_q[1]->flags0 = ships_q[1]->flags0 & 0xFB;
        ships_q[1]->flags0 = ships_q[1]->flags0 & 0xF7;
        ships_q[1]->flags0 = ships_q[1]->flags0 & 0xDF;
        play_players_q = 0;
        task_end(w);
        return;
    }
    ship_pair_point(0, w);
    ship_pair_point(1, w);
    w->frame = w->frame + 1;
}
