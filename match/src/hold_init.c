/* hold_init.c: the start of a side of the holding task (hold_init.h): side k's place, angles, start and goal are copied
   from its ship, and the ship is hidden (its flags' bit 4). */
#include "sdk.h"
#include "player.h"
#include "player_update.h"
#include "hold_init.h"

/* the goal of a side by its colour, and the goal's angles by colour: data of the holding task */
Float hold2_goal_tab[6] = { -4.5f, -25.5f, 0.0f, 12.5f, -15.0f, 0.0f };                 /* 8C114798 */
Sint32 hold2_goal_rot_tab[6] = { 0, 0, 0x30000, 0, 0, -0x20000 };                       /* 8C1147B0 */

/* 8C0CF0D8: side k (when it is held): its place is its ship's place (+0x60), its angles and its start's angles are the
   ship's (+0x84, +0x88 and the heading), its start is its place, its goal and goal's angles are from the tables by its
   colour; then its ship is hidden (flags bit 4) */
void hold_side_init(Uint32 k, HoldWork *w)
{
    Player *s;
    Sint32 c;

    k &= 0xFF;
    if (w->side[k] >= 0) {
        s = ships_q[k];
        c = w->side[k] * 3;
        w->pos[k].x = s->pos[0];
        w->pos[k].y = s->pos[1];
        w->pos[k].z = s->pos[2];
        w->rot[k][0] = s->unk_80[1];
        w->rot[k][1] = s->unk_80[2];
        w->rot[k][2] = s->heading;
        w->start[k] = w->pos[k];
        w->goal[k].x = hold2_goal_tab[c];
        w->goal[k].y = hold2_goal_tab[c + 1];
        w->goal[k].z = hold2_goal_tab[c + 2];
        w->start_rot[k][0] = s->unk_80[1];
        w->start_rot[k][1] = s->unk_80[2];
        w->start_rot[k][2] = s->heading;
        w->goal_rot[k][0] = hold2_goal_rot_tab[c];
        w->goal_rot[k][1] = hold2_goal_rot_tab[c + 1];
        w->goal_rot[k][2] = hold2_goal_rot_tab[c + 2];
    }
    ships_q[k]->flags0 |= 4;
}
