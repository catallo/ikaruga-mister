/* ship_aim.c: the angle from a place to the ships (ship_aim.h): the aim point is the ships' average when both play, one
   ship's place when one does, else the origin. */
#include "sdk.h"
#include "player.h"
#include "player_update.h"
#include "ship_pair_rise.h"
#include "ship_aim.h"

/* 8C0CA394: the angle (Ninja's, 0x10000 a turn) from pos (x, y) to the aim point: play_mode 3 gives the average of the
   two ships' places, 1 ship 0's, 2 ship 1's, anything else the origin. atan2f of the difference's x (negated) and y */
Sint32 aim_at_players(Float *pos)
{
    Float x, y;

    if (play_mode == 3) {
        x = (ships_q[0]->pos[0] + ships_q[1]->pos[0]) * 0.5f;
        y = (ships_q[0]->pos[1] + ships_q[1]->pos[1]) * 0.5f;
    } else if (play_mode == 1) {
        x = ships_q[0]->pos[0];
        y = ships_q[0]->pos[1];
    } else if (play_mode == 2) {
        x = ships_q[1]->pos[0];
        y = ships_q[1]->pos[1];
    } else {
        x = 0.0f;
        y = 0.0f;
    }
    return (Sint32)(atan2f(pos[0] - x, y - pos[1]) * 10430.381f);
}
