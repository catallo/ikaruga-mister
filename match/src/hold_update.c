/* hold_update.c: the holding thing's update (hold_update.h): a state machine of 6 states that takes the two ships (the sides
   held), swings them on their way, lets them go, and gives them back; after it each held side's point is found. */
#include "sdk.h"
#include "task.h"
#include "player.h"
#include "player_update.h"
#include "script.h"
#include "ship_fx.h"
#include "ship_pair_rise.h"
#include "tween.h"
#include "hold.h"
#include "hold_side.h"
#include "hold_update.h"

/* 8C0CDE7C: the holding thing's update. 0: at its frame 22 the two parts are set up; 1: the goals' turns go on (a side's
   colour sets the way, +-0x20) and the progress rises by 0xC0 until both have arrived; 2: for 100 frames the same turns,
   then the burst flags clear and both sides stow; 3: the turns of the starts (and of the goals once a side's burst is made)
   go on, the progress rises from frame 20, the waves are made, at frame 140 the camera is let go (its tweens) and when both
   have arrived the sides are released and the camera's angle tweens; 4: the starts' turns, the progress by 0x100, at
   0x4000 the camera's angle and place tween, until both have arrived; 5: when the camera is on, each held ship is put at
   its side's place with a charge, the ships' flags and input cleared, play_players_q 0, and the task ends (no point).
   Then (not in state 5) each held side's point is found at its place and angles, and the frame goes up. */
void hold_update(void *work)
{
    HoldWork *w = work;
    NJS_POINT3 v = { 0.0f, 0.0f, 1.0f };
    Sint8 k;

    switch (w->state) {
    case 0:
        if (w->frame == 22) {
            hold_part_setup(0, w);
            hold_part_setup(1, w);
            w->progress = 0;
            w->frame = 0;
            w->state++;
        }
        break;
    case 1:
        for (k = 0; k < 2; k++) {
            if (w->side[k] >= 0) {
                if (w->side[k] == 0) {
                    w->goal_rot[k][2] -= 0x20;
                } else {
                    w->goal_rot[k][2] += 0x20;
                }
            }
        }
        hold_follow(0, w);
        hold_follow(1, w);
        w->progress += 0xC0;
        if (hold_arrived(w) == 0) {
            break;
        }
        w->frame = 0;
        w->state++;
        break;
    case 2:
        for (k = 0; k < 2; k++) {
            if (w->side[k] >= 0) {
                if (w->side[k] == 0) {
                    w->rot[k][2] -= 0x20;
                } else {
                    w->rot[k][2] += 0x20;
                }
            }
        }
        if (w->frame++ > 100) {
            w->burst[1] = 0;
            w->burst[0] = 0;
            hold_stow(0, w);
            hold_stow(1, w);
            w->progress = 0;
            w->frame = 0;
            w->state++;
        }
        break;
    case 3:
        for (k = 0; k < 2; k++) {
            if (w->side[k] >= 0) {
                if (w->side[k] == 0) {
                    w->start_rot[k][2] -= 0x20;
                    if (w->burst[k] != 0) {
                        w->goal_rot[k][2] -= 0x100;
                    }
                } else {
                    w->start_rot[k][2] += 0x20;
                    if (w->burst[k] != 0) {
                        w->goal_rot[k][2] += 0x100;
                    }
                }
            }
        }
        if (w->frame >= 20) {
            w->progress += 0xC0;
        }
        hold_wave_step(0, w);
        hold_wave_step(1, w);
        if (w->frame == 140) {
            DAT_8c1e7e90->on = 0;
            tween_int_start(0x80, &stage_state_q.flags[14], &stage_state_q.cam_ang_add[2], 0x800, 200);
            tween_int_start(0x80, &stage_state_q.flags[14], &stage_state_q.cam_ang_add[2], 0, 160);
        }
        if (hold_arrived(w) == 0) {
            break;
        }
        hold_release(0, w);
        hold_release(1, w);
        w->progress = 0;
        w->frame = 0;
        *(Float *)w->unk_9c = 0.0f;
        w->state++;
        tween_int_start(0x80, &stage_state_q.flags[15], &stage_state_q.cam_ang_add[3], 0xA00, 200);
        tween_int_start(0x80, &stage_state_q.flags[15], &stage_state_q.cam_ang_add[3], -0x600, 200);
        tween_int_start(0x80, &stage_state_q.flags[15], &stage_state_q.cam_ang_add[3], 0, 60);
        break;
    case 4:
        for (k = 0; k < 2; k++) {
            if (w->side[k] >= 0) {
                if (w->side[k] == 0) {
                    w->start_rot[k][2] -= 0x100;
                } else {
                    w->start_rot[k][2] += 0x100;
                }
            }
        }
        w->progress += 0x100;
        if (w->progress == 0x4000) {
            tween_int_start(0x80, &stage_state_q.flags[12], &stage_state_q.cam_ang_add[0], -0x1800, 150);
            tween_int_start(0x80, &stage_state_q.flags[12], &stage_state_q.cam_ang_add[0], -0x1800, 170);
            tween_int_start(0x80, &stage_state_q.flags[12], &stage_state_q.cam_ang_add[0], -0x4000, 100);
            tween_float_start(32.0f, 0x80, &stage_state_q.flags[10], &stage_state_q.cam_pos_add[1], 320);
            tween_float_start(0.0f, 0x80, &stage_state_q.flags[10], &stage_state_q.cam_pos_add[1], 100);
        }
        if (hold_arrived(w) == 0) {
            break;
        }
        w->state++;
        break;
    case 5:
        if (DAT_8c1e7e90->on == 1) {
            if (w->side[0] >= 0) {
                ships_q[0]->pos[0] = w->pos[0].x;
                ships_q[0]->pos[1] = w->pos[0].y;
                ships_q[0]->pos[2] = w->pos[0].z;
                charge_create(0);
            }
            if (w->side[1] >= 0) {
                ships_q[1]->pos[0] = w->pos[1].x;
                ships_q[1]->pos[1] = w->pos[1].y;
                ships_q[1]->pos[2] = w->pos[1].z;
                charge_create(1);
            }
            ships_q[0]->flags0 &= 0xFC;
            player_clear_input(0);
            ships_q[0]->move_speed = 0.5f;
            ships_q[0]->flags0 &= 0xFB;
            ships_q[0]->flags0 &= 0xF7;
            ships_q[0]->flags0 &= 0xDF;
            ships_q[1]->flags0 &= 0xFC;
            player_clear_input(1);
            ships_q[1]->move_speed = 0.5f;
            ships_q[1]->flags0 &= 0xFB;
            ships_q[1]->flags0 &= 0xF7;
            ships_q[1]->flags0 &= 0xDF;
            play_players_q = 0;
            task_end(w);
            return;
        }
        break;
    }
    if (w->side[0] >= 0) {
        njPushMatrixEx();
        njTranslateEx(&w->pos[0]);
        njRotateX(0, w->rot[0][0]);
        njRotateY(0, w->rot[0][1]);
        njRotateZ(0, w->rot[0][2]);
        njCalcPointEx(&v, &w->pt[0]);
        njPopMatrixEx();
    }
    if (w->side[1] >= 0) {
        njPushMatrixEx();
        njTranslateEx(&w->pos[1]);
        njRotateX(0, w->rot[1][0]);
        njRotateY(0, w->rot[1][1]);
        njRotateZ(0, w->rot[1][2]);
        njCalcPointEx(&v, &w->pt[1]);
        njPopMatrixEx();
    }
    w->frame++;
}
