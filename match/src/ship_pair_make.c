/* ship_pair_make.c: the two ways the ship pair's task is made (ship_pair_rise.h): the opening (ship_pair_create, with the
   update FUN_8c0b6d64 of ship_pair.c) and the rise (ship_pair_rise_create, with ship_pair_rise). Both give the work its
   sides (each ship's colour, or -1 for a ship that is off: from play_mode, or from the scores when play_mode is 3),
   take the ships out of the player's control, and set the stage's flags. */
#include "sdk.h"
#include "task.h"
#include "player.h"
#include "player_update.h"
#include "score.h"
#include "wing_alt.h"
#include "ship_pair.h"
#include "ship_pair_rise.h"

extern Uint8 DAT_8c1e7d50;              /* 8C1E7D50: a stage flag (the pair sets bits 1 and 3) */

void FUN_8c0b6d64(void *work);          /* 8C0B6D64: the opening's update (ship_pair.c's routines are its parts) */
void ship_pair_rise(void *work);        /* 8C0B768C: the rise's update (ship_pair_rise.c) */

/* 8C0B72B0: the pair of ships' opening: its task (list 2, 0x15C bytes) with the update FUN_8c0b6d64 and the draw
   wing_alt_draw; its sides; no flares; no bursts. Then the ships are off the player's input (flags0 bits 2, 8 and 0x20,
   the direction bytes of player_dir_q masked with 0x8F), the players in play are 3 and stage flags 8C1E7D50
   bits 1 and 3 set */
void ship_pair_create(void)
{
    ShipPair *w;

    w = task_create(FUN_8c0b6d64, (void (*)(void *))wing_alt_draw, 0x15C, 2);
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
        w->burst[0] = 0;
        w->burst[1] = 0;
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
    DAT_8c1e7d50 = DAT_8c1e7d50 | 10;
}

/* 8C0B797C: the rise's task: as ship_pair_create, with the update ship_pair_rise; its burst bytes are not cleared */
void ship_pair_rise_create(void)
{
    ShipPair *w;

    w = task_create(ship_pair_rise, (void (*)(void *))wing_alt_draw, 0x15C, 2);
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
    DAT_8c1e7d50 = DAT_8c1e7d50 | 10;
}
