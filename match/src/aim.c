/* aim.c: aiming at the ships. The players' mode (DAT_8c174e4c: 1 the first ship only, 2 the second only, 3 both, 0
   the nearer of the two) says which ship a shot is for; aim_angle is the angle from a place to that ship (atan2f,
   16-bit angles), aim_turn turns an angle toward it by at most a step, and aim_lerp blends two places by an angle's
   cosine. */
#include "sdk.h"
#include "player.h"
#include "player_update.h"
#include "aim.h"

extern Uint8 DAT_8c174e4c;             /* 8C174E4C: the players' mode (above) */
extern Sint32 angle_diff(Uint32 a, Uint16 b);   /* 8C088B00: a minus b, wrapped into -0x7FFF..0x7FFF (shot.h) */

/* 8C0944C8: 1 when the second ship is nearer to pos than the first (squared distances, x and y) */
Sint32 aim_is_second_nearer(Float *pos)
{
    Float dx0 = ships_q[0]->pos[0] - pos[0];
    Float dx1 = ships_q[1]->pos[0] - pos[0];
    Float dy0 = ships_q[0]->pos[1] - pos[1];
    Float dy1 = ships_q[1]->pos[1] - pos[1];

    return dx1 * dx1 + dy1 * dy1 < dy0 * dy0 + dx0 * dx0;
}

/* 8C094504: the ship nearer to pos (the first or the second) */
Player *aim_nearest_ship(Float *pos)
{
    Uint32 i = aim_is_second_nearer(pos);

    return ships_q[i & 0xFF];
}

/* 8C094524: the ship aim_nearest_ship would give, by the mode: 1 the first, 2 the second, else the nearer */
Sint32 aim_player_index(Float *pos)
{
    if (DAT_8c174e4c == 1) {
        return 0;
    }
    if (DAT_8c174e4c == 2) {
        return 1;
    }
    return aim_is_second_nearer(pos);
}

/* 8C094550: the angle from pos to the ship which = 0 (the first, or the nearer as the mode says), 1 (the second,
   likewise) or 2 (the mode's ship: 3 the nearer, 1 the first, 2 the second), as 16-bit radians: atan2f of the
   ship's place less pos */
Sint32 aim_angle(Uint32 which, Float *pos)
{
    Player *s;
    Uint32 w = which & 0xFF;

    if (w == 0) {
        if ((DAT_8c174e4c & 1) != 0) {
            s = ships_q[0];
        } else if ((DAT_8c174e4c & 2) != 0) {
            s = ships_q[1];
        } else {
            s = aim_nearest_ship(pos);
        }
    } else if (w == 1) {
        if ((DAT_8c174e4c & 2) != 0) {
            s = ships_q[1];
        } else if ((DAT_8c174e4c & 1) != 0) {
            s = ships_q[0];
        } else {
            s = aim_nearest_ship(pos);
        }
    } else if (w == 2) {
        if (DAT_8c174e4c == 3) {
            s = aim_nearest_ship(pos);
        } else if (DAT_8c174e4c == 1) {
            s = ships_q[0];
        } else if (DAT_8c174e4c == 2) {
            s = ships_q[1];
        } else {
            s = aim_nearest_ship(pos);
        }
    }
    return (Sint32)(atan2f(pos[0] - s->pos[0], s->pos[1] - pos[1]) * 10430.381f);
}

/* 8C094630: an angle turned from cur toward target by at most step (the first argument is not used): target when it is
   within step of cur, else cur one step toward it */
Sint32 aim_turn(Sint32 unused, Sint32 cur, Sint32 step, Sint32 target)
{
    Sint32 d = angle_diff(target, cur);
    Sint32 m = d < 1 ? -d : d;

    if (step < m) {
        return cur + (d > 0 ? step : -step);
    }
    return target;
}

/* 8C094674: aim_turn toward the angle aim_angle gives for which at pos */
Sint32 aim_turn_to(Uint32 which, Float *pos, Sint32 cur, Sint32 step)
{
    return aim_turn(0, cur, step, aim_angle(which, pos));
}

/* 8C0946A8: out = a and b blended by (cos ang + 1) / 2 (a at 1, b at 0); returns b's z */
Float aim_lerp(Float *out, Float *a, Float *b, Angle ang)
{
    Float c = njCos(ang);
    Float t = (c + 1.0f) * 0.5f;
    Float u = 1.0f - t;
    Float z;

    out[0] = a[0] * t + b[0] * u;
    out[1] = a[1] * t + b[1] * u;
    z = b[2];
    out[2] = z * u + a[2] * t;
    return z;
}

/* 8C094710: 1 when pos is farther than r from the ship aim_player_index gives it */
Sint32 aim_beyond(Float r, Float *pos)
{
    Sint32 i = aim_player_index(pos);
    Player *s = ships_q[i];
    Float dx = pos[0] - s->pos[0];
    Float dy = pos[1] - s->pos[1];

    return r < dy * dy + dx * dx;
}
