/* stage4_rise.c: stage 4's ships rise (stage4_rise.h), the start that makes it (stage4_rise_make, called from stage 4's
   script) and its update, in states: 0 waits for frame 0x16 and places the ships (FUN_8c0c1884 for each); 1 turns the
   ships' first words (+0x88, +0x94) by 0x40 or -0x40 a frame, moves them (FUN_8c0c0f08) and sweeps 0xA0 a frame until
   the helper (8C0C0B04) says the sweep is past 0x7FFF, then sets their places (FUN_8c0c1a24); 2 turns +0x70 and +0x7C
   the same way while the sweep goes on, until the same test; 3 counts 0x3D frames, then gives the ships back to the
   players (their places, charge waves, input cleared, the start's move speed 0.5, flags) and ends the task. */
#include "sdk.h"
#include "task.h"
#include "player.h"
#include "player_update.h"
#include "script.h"
#include "ship_fx.h"
#include "ship_pair_rise.h"
#include "stage4_rise.h"

extern void FUN_8c0c0964(void *work);       /* 8C0C0964: the rise's draw (it draws nothing of its own) */
extern void FUN_8c0c1884(Uint32 i, StageRise *w);    /* 8C0C1884: ship i's place, from the ship (before the rise) */
extern void FUN_8c0c0f08(Uint32 i, StageRise *w);    /* 8C0C0F08: ship i's place, one step on */
extern void FUN_8c0c1a24(Uint32 i, StageRise *w);    /* 8C0C1A24: ship i's place, set for the end */
extern Sint32 FUN_8c0c0b04(StageRise *w);           /* 8C0C0B04: the places and sweep of both ships; 1 when the sweep is past 0x7FFF */
extern Uint8 DAT_8c1e7d50;                  /* 8C1E7D50: a stage flag (the rise sets bits 1 and 3) */
extern Uint8 player_dir_q[4];               /* 8C1E7E84: the players' direction bytes */

/* 8C0C1D7C: makes the rise (task stage4_rise, FUN_8c0c0964, list 2, work 0x150): state 0, counter 0; each ship on by
   the play mode: with mode 3 (the scores decide the side) the first ship when its stage value (+0x68) is below the second's
   (+0x6C, unsigned), else the second; otherwise the ships in play. Then the ships are flagged for the rise (their flags,
   direction bytes, play_players_q 3, the stage flag at +0x2C bits 1 and 3) */
void stage4_rise_make(void)
{
    StageRise *w = task_create(stage4_rise, FUN_8c0c0964, 0x150, 2);

    if (w != 0) {
        w->state = 0;
        w->counter = 0;
        if (play_mode == 3) {
            if (*(Uint32 *)((Uint8 *)&stage_state_q + 0x68) < *(Uint32 *)((Uint8 *)&stage_state_q + 0x6C)) {
                w->on[0] = 1;
                w->on[1] = 0;
            } else {
                w->on[0] = 0;
                w->on[1] = 1;
            }
        } else {
            w->on[0] = -1;
            w->on[1] = -1;
            if ((play_mode & 1) != 0) {
                w->on[0] = 0;
            }
            if ((play_mode & 2) != 0) {
                w->on[1] = 0;
            }
        }
        w->unk_138 = 0;
        w->unk_13C = 0;
    }
    ships_q[0]->flags0 |= 2;
    player_dir_q[0] &= 0x8f;
    player_dir_q[1] &= 0x8f;
    ships_q[0]->flags0 |= 8;
    ships_q[0]->flags0 |= 0x20;
    ships_q[1]->flags0 |= 2;
    player_dir_q[2] &= 0x8f;
    player_dir_q[3] &= 0x8f;
    ships_q[1]->flags0 |= 8;
    ships_q[1]->flags0 |= 0x20;
    play_players_q = 3;
    DAT_8c1e7d50 |= 2;
    DAT_8c1e7d50 |= 8;
}

/* 8C0C1B18: the rise's update, by state (see the file's comment): the counter goes up a frame, reset to 0 at the change
   out of states 0 and 2; state 3 ends the rise when the counter is past 0x3C */
void stage4_rise(void *work)
{
    StageRise *w = work;

    if (w->state == 0) {
        if (w->counter == 0x16) {
            FUN_8c0c1884(0, w);
            FUN_8c0c1884(1, w);
            w->ang88[1][1] = 0;
            w->counter = 0;
            w->state = w->state + 1;
        }
    } else if (w->state == 1) {
        if (w->on[0] >= 0) {
            w->ang88[0][0] += 0x40;
        }
        if (w->on[1] >= 0) {
            w->ang88[1][0] += -0x40;
        }
        FUN_8c0c0f08(0, w);
        FUN_8c0c0f08(1, w);
        w->ang88[1][1] += 0xa0;
        if (FUN_8c0c0b04(w) != 0) {
            FUN_8c0c1a24(0, w);
            FUN_8c0c1a24(1, w);
            w->ang88[1][1] = 0;
            w->state = w->state + 1;
        }
    } else if (w->state == 2) {
        if (w->on[0] >= 0) {
            w->ang70[0][0] += 0x40;
        }
        if (w->on[1] >= 0) {
            w->ang70[1][0] += -0x40;
        }
        w->ang88[1][1] += 0xa0;
        if (FUN_8c0c0b04(w) != 0) {
            w->counter = 0;
            w->state = w->state + 1;
        }
    } else if (w->state == 3 && w->counter > 0x3c) {
        if (w->on[0] >= 0) {
            ships_q[0]->pos[0] = w->place[0][0];
            ships_q[0]->pos[1] = w->place[0][1];
            ships_q[0]->pos[2] = w->place[0][2];
            charge_create(0);
        }
        if (w->on[1] >= 0) {
            ships_q[1]->pos[0] = w->place[1][0];
            ships_q[1]->pos[1] = w->place[1][1];
            ships_q[1]->pos[2] = w->place[1][2];
            charge_create(1);
        }
        ships_q[0]->flags0 &= 0xfc;
        player_clear_input(0);
        ships_q[0]->move_speed = 0.5f;
        ships_q[0]->flags0 &= 0xfb;
        ships_q[0]->flags0 &= 0xf7;
        ships_q[0]->flags0 &= 0xdf;
        ships_q[1]->flags0 &= 0xfc;
        player_clear_input(1);
        ships_q[1]->move_speed = 0.5f;
        ships_q[1]->flags0 &= 0xfb;
        ships_q[1]->flags0 &= 0xf7;
        ships_q[1]->flags0 &= 0xdf;
        play_players_q = 0;
        task_end(work);
        return;
    }
    w->counter = w->counter + 1;
}
