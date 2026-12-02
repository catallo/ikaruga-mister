/* wing_pair_update.c: the update of the wing pair's task (shot_task_start makes it; draw wing_pair_draw; work
   WingPair, 0x15C bytes, list 2). Its state (+1) runs the pair: 0 copies the ships' places and angles until frame
   0x20, then starts them; 1 flies the pair in (dual_place_all) and takes the ships' input; 2 plays the frames until
   its mode is over 3; 3 speeds the pair up (its place along y by the speed) until it arrives; 4 with mode 6 is the
   end (the camera is on again, players_dec_26, the task ends). Its mode (+0) is a script of the camera's tweens, by
   frame: 0 at 0x16 turns two camera angles, 1 and 2 raise and lower a rate (+0xC), 3 and 4 brake the stage and turn
   an angle, 5 waits for the tween. While the mode is up to 4 its level (+8, up by the rate to 1) sets a camera
   angle (boss2_mix). Last, each side's wave point (+0xC4, +0xD0) is worked out in the stage's matrix. */
#include "sdk.h"
#include "task.h"
#include "player.h"
#include "player_update.h"
#include "script.h"
#include "tween.h"
#include "dual_place.h"
#include "boss2_flare.h"
#include "wing_pair.h"
#include "wing_pair_update.h"

extern Uint8 play_players_q;                        /* 8C174E50 */
extern void players_dec_26(void);                   /* 8C08260C */
extern Float DAT_8c0e85e8[2];                       /* 8C0E85E8: each colour's speed factor along y */
extern Float DAT_8c0e85f0[3];                       /* 8C0E85F0: the wave's point in the ship's matrix */
extern void shot_side_reset(Uint32 side, Uint8 *s); /* 8C0A5F64 (shot_fx.c) */

/* the pair's own floats, by offset: its level (+8) goes up by its rate (+0xC) */
#define LEVEL(w) (*(Float *)((Uint8 *)(w) + 8))
#define RATE(w) (*(Float *)((Uint8 *)(w) + 0xC))

/* two floats and a point, copied as words */
typedef struct F2 { Float v[2]; } F2;
typedef struct F3 { Float v[3]; } F3;

/* 8C0A602C: the pair's update */
void wing_pair_update(WingPair *w)
{
    F2 tbl;
    F3 pt;
    Uint8 st = w->state;

    if (st == 4 && w->mode == 6) {
        DAT_8c1e7e90->on = 1;
        wing_pair_ship_apply(0, w);
        wing_pair_ship_apply(1, w);
        play_players_q = 0;
        players_dec_26();
        task_end(w);
        return;
    }
    if (st == 0) {
        if (w->side[0] >= 0) {
            w->ship_pos[0][0] = ships_q[0]->pos[0];
            w->ship_pos[0][1] = ships_q[0]->pos[1];
            w->ship_pos[0][2] = ships_q[0]->pos[2];
            w->ship_ang[0][0] = ships_q[0]->unk_80[1];
            w->ship_ang[0][1] = ships_q[0]->unk_80[2];
            w->ship_ang[0][2] = ships_q[0]->heading;
        }
        if (w->side[1] >= 0) {
            w->ship_pos[1][0] = ships_q[1]->pos[0];
            w->ship_pos[1][1] = ships_q[1]->pos[1];
            w->ship_pos[1][2] = ships_q[1]->pos[2];
            w->ship_ang[1][0] = ships_q[1]->unk_80[1];
            w->ship_ang[1][1] = ships_q[1]->unk_80[2];
            w->ship_ang[1][2] = ships_q[1]->heading;
        }
        if ((Uint16)w->frame == 0x20) {
            DAT_8c1e7e90->on = 0;
            w->acc = 0;
            wing_pair_start(0, w);
            wing_pair_start(1, w);
            ships_q[0]->flags0 = ships_q[0]->flags0 | 4;
            ships_q[1]->flags0 = ships_q[1]->flags0 | 4;
            w->state = w->state + 1;
        }
    } else if (st == 1) {
        wing_pair_follow(0, w);
        wing_pair_follow(1, w);
        w->acc = w->acc + 0xC0;
        if (dual_place_all((DualPlace *)w) != 0) {
            ships_q[0]->flags0 = ships_q[0]->flags0 | 1;
            ships_q[0]->flags0 = ships_q[0]->flags0 | 2;
            player_clear_input(0);
            ships_q[1]->flags0 = ships_q[1]->flags0 | 1;
            ships_q[1]->flags0 = ships_q[1]->flags0 | 2;
            player_clear_input(1);
            w->state = w->state + 1;
        }
    } else if (st == 2) {
        wing_pair_frame(0, w);
        wing_pair_frame(1, w);
        if (w->mode > 3) {
            w->acc = 0;
            shot_side_reset(0, (Uint8 *)w);
            shot_side_reset(1, (Uint8 *)w);
            w->speed = 0.0f;
            w->state = w->state + 1;
        }
    } else if (st == 3) {
        wing_pair_frame(0, w);
        wing_pair_frame(1, w);
        if (2.0f > w->speed) {
            w->speed = w->speed + 0.1f;
        }
        tbl = *(F2 *)DAT_8c0e85e8;
        if (w->side[0] >= 0) {
            w->place[0][1] = w->speed * tbl.v[w->side[0]] + w->place[0][1];
        }
        if (w->side[1] >= 0) {
            w->place[1][1] = w->speed * tbl.v[w->side[1]] + w->place[1][1];
        }
        w->acc = w->acc + 0x58;
        if (dual_place_all((DualPlace *)w) != 0) {
            w->state = w->state + 1;
        }
    }
    switch (w->mode) {
    case 0:
        if ((Uint16)w->frame == 0x16) {
            tween_int_start(0x80, &stage_state_q.flags[14], &stage_state_q.cam_ang_add[2], 0xD00, 300);
            tween_int_start(0x80, &stage_state_q.flags[15], &stage_state_q.cam_ang_add[3], 0x2BF, 300);
            w->mode = w->mode + 1;
        }
        break;
    case 1:
        if (0.001f > RATE(w)) {
            RATE(w) = RATE(w) + 5e-05f;
        } else {
            w->mode = w->mode + 1;
        }
        break;
    case 2:
        if (RATE(w) > 0.0007f) {
            RATE(w) = RATE(w) - 5e-05f;
        } else {
            tween_int_start(0x80, &stage_state_q.flags[14], &stage_state_q.cam_ang_add[2], 0x10000, 0x1A4);
            w->mode = w->mode + 1;
        }
        break;
    case 3:
        if (LEVEL(w) > 0.75f) {
            tween_int_start(0x80, &stage_state_q.flags[15], &stage_state_q.cam_ang_add[3], 0, 100);
            stage_state_q.speed_to = 8.0f;
            stage_state_q.accel = 0.1f;
            w->mode = w->mode + 1;
        }
        if ((Uint16)w->frame > 0x15E) {
            RATE(w) = RATE(w) + 0.0001f;
        }
        break;
    case 4:
        if ((Uint16)w->frame == 0x244) {
            stage_brake_create(19675.44140625f, 0.025f);
        }
        if ((Uint16)w->frame == 0x271) {
            tween_int_start(0x80, &stage_state_q.flags[12], &stage_state_q.cam_ang_add[0], -0x14000, 0x113);
            w->mode = w->mode + 1;
        }
        RATE(w) = RATE(w) * 0.9595f;
        break;
    case 5:
        if (stage_state_q.flags[12] == 0) {
            w->mode = w->mode + 1;
        }
        break;
    }
    if (w->mode <= 4) {
        LEVEL(w) = LEVEL(w) + RATE(w);
        if (LEVEL(w) > 1.0f) {
            LEVEL(w) = 1.0f;
        }
        stage_state_q.cam_ang_add[0] = boss2_mix(LEVEL(w));
    }
    w->frame = w->frame + 1;
    njPushMatrixEx();
    pt = *(F3 *)DAT_8c0e85f0;
    njTranslateEx(&stage_state_q.path_pos);
    njRotateY(0, stage_state_q.path_ang[1]);
    njRotateX(0, stage_state_q.path_ang[0]);
    njRotateZ(0, -stage_state_q.path_extra);
    njRotateY(0, stage_state_q.path_ang[2]);
    if (w->side[0] >= 0) {
        njPushMatrixEx();
        njTranslate(0, w->ship_pos[0][0], DAT_8c1e7e90->unk_94 - (Float)DAT_8c1e7e90->dist, -w->ship_pos[0][1]);
        njRotateZ(0, w->ship_ang[0][2]);
        njCalcPointEx((NJS_POINT3 *)&pt, (NJS_POINT3 *)w->wave_pos[0]);
        njPopMatrixEx();
    }
    if (w->side[1] >= 0) {
        njPushMatrixEx();
        njTranslate(0, w->ship_pos[1][0], DAT_8c1e7e90->unk_94 - (Float)DAT_8c1e7e90->dist, -w->ship_pos[1][1]);
        njRotateZ(0, w->ship_ang[1][2]);
        njCalcPointEx((NJS_POINT3 *)&pt, (NJS_POINT3 *)w->wave_pos[1]);
        njPopMatrixEx();
    }
    njPopMatrixEx();
}
