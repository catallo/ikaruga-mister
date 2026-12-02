/* aim.h: aiming at the ships (match/src/aim.c): which ship is nearer to a place, the angle from a place to a ship
   (by the mode the players are in, DAT_8c174e4c), and the turn of an angle toward it by a step. */
#ifndef AIM_H
#define AIM_H

#include "sdk.h"
#include "player.h"

Sint32 aim_is_second_nearer(Float *pos);                      /* 8C0944C8 */
Player *aim_nearest_ship(Float *pos);                         /* 8C094504 */
Sint32 aim_player_index(Float *pos);                          /* 8C094524 */
Sint32 aim_angle(Uint32 which, Float *pos);                   /* 8C094550 */
Sint32 aim_turn(Sint32 unused, Sint32 cur, Sint32 step, Sint32 target);   /* 8C094630 */
Sint32 aim_turn_to(Uint32 which, Float *pos, Sint32 cur, Sint32 step);    /* 8C094674 */
Float aim_lerp(Float *out, Float *a, Float *b, Angle ang);    /* 8C0946A8 */
Sint32 aim_beyond(Float r, Float *pos);                       /* 8C094710 */

#endif
