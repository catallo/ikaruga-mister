/* hold_side.c: the holding thing's routines for its two sides (hold_side.h): the start that follows the ship while it moves
   (hold_follow), the way back by colour (hold_stow), the flash and burst waves and their flares (hold_wave_step), the release
   (hold_release), and the task's make (hold_make). */
#include "sdk.h"
#include "task.h"
#include "player.h"
#include "player_update.h"
#include "score.h"
#include "script.h"
#include "ship_pair_rise.h"
#include "sound.h"
#include "wave_fx.h"
#include "flare_fx.h"
#include "hold_side.h"

extern void hold_update(void *work);                   /* 8C0CDE7C: the holding thing's update (hold_update.c) */
extern void hold_draw(void *work);                      /* 8C0CD488: its draw (hold.c) */
extern Wave *wave_flash_make(Uint32 bank, Float *pos, Sint32 *rot);   /* 8C0CD658: a flash wave (wave_make.c) */
extern Wave *wave_fade_make(Uint32 bank, Float *pos, Sint32 *rot);    /* 8C0CD710: a fade wave (wave_make.c) */

/* the tables (data): the stow's goal by colour (a place: 3 floats each) and its goal's angles by colour */
Float hold_goal_tab[6] = { -9.5f, 2.0f, -14.5f, 7.3f, 15.0f, -27.5f };                  /* 8C11475C */
Sint32 hold_goal_rot_tab[6] = { 0x2000, -0x180, -0xE800, 0x3000, 0x480, 0x11800 };     /* 8C114774 */

/* 8C0CDA34: side k's start is its ship's place while the ship's move speed is above 0 (the ship's place copied to the
   start, and the speed down 0.025 a frame, to 0) */
void hold_follow(Uint32 k, HoldWork *w)
{
    Player *s;

    k &= 0xFF;
    if (w->side[k] >= 0) {
        s = ships_q[k];
        if (s->move_speed > 0.0f) {
            w->start[k].x = s->pos[0];
            w->start[k].y = s->pos[1];
            w->start[k].z = s->pos[2];
            s->move_speed = s->move_speed - 0.025f;
            if (s->move_speed <= 0.0f) {
                s->move_speed = 0.0f;
            }
        }
    }
}

/* 8C0CDAB0: side k goes back to the ship: its place is the start, its goal is from the stow table by colour, its angles
   are the start's angles, its goal's angles are from the angle table by colour, and both its flares go on a state */
void hold_stow(Uint32 k, HoldWork *w)
{
    Sint32 s;

    k &= 0xFF;
    if (w->side[k] >= 0) {
        s = w->side[k];
        w->start[k] = w->pos[k];
        w->goal[k].x = hold_goal_tab[s * 3];
        w->goal[k].y = hold_goal_tab[s * 3 + 1];
        w->goal[k].z = hold_goal_tab[s * 3 + 2];
        w->start_rot[k][0] = w->rot[k][0];
        w->start_rot[k][1] = w->rot[k][1];
        w->start_rot[k][2] = w->rot[k][2];
        w->goal_rot[k][0] = hold_goal_rot_tab[s * 3];
        w->goal_rot[k][1] = hold_goal_rot_tab[s * 3 + 1];
        w->goal_rot[k][2] = hold_goal_rot_tab[s * 3 + 2];
        w->flare_a[k]->state = w->flare_a[k]->state + 1;
        w->flare_b[k]->state = w->flare_b[k]->state + 1;
    }
}

/* 8C0CDC54: side k's waves: its flash at frame 8 (38 for side 1) at its point, the flash's bank 4 when the ship's colour is
   not 0; at frame 32 (62 for side 1) the fade wave is made and the flash ends, both flares go on a state, the sound 0x11
   plays, and the side's burst flag is set */
void hold_wave_step(Uint32 k, HoldWork *w)
{
    Sint32 base;
    Uint32 colour;
    Sint32 zero_a[3];
    Sint32 zero_b[3];

    k &= 0xFF;
    if (w->side[k] >= 0) {
        base = w->side[k] == 0 ? 0 : 0x1e;
        if (w->frame == base + 8) {
            colour = 0;
            if (ships_q[k]->side != 0) {
                colour = 4;
            }
            zero_a[0] = 0;
            zero_a[1] = 0;
            zero_a[2] = 0;
            w->wave[k] = wave_flash_make(colour, (Float *)&w->pt[k], zero_a);
        } else if (w->frame == base + 0x20) {
            colour = 0;
            if (ships_q[k]->side != 0) {
                colour = 4;
            }
            zero_b[0] = 0;
            zero_b[1] = 0;
            zero_b[2] = 0;
            wave_fade_make(colour, (Float *)&w->pt[k], zero_b);
            task_end(w->wave[k]);
            w->flare_a[k]->state = w->flare_a[k]->state + 1;
            w->flare_b[k]->state = w->flare_b[k]->state + 1;
            snd_midi_play(0, 0x11);
            w->burst[k] = 1;
        }
    }
}

/* 8C0CDD90: side k is let go: its place is the start, its goal is (-10 for side 0, 10 for side 1; -25 on y; 0 on z), its
   angles are the start's, its goal's angles are (0x4000, 0, and 0xFFFE0000 for colour 0, else 0x20000) */
void hold_release(Uint32 k, HoldWork *w)
{
    k &= 0xFF;
    if (w->side[k] >= 0) {
        w->start[k].x = w->pos[k].x;
        w->start[k].y = w->pos[k].y;
        w->start[k].z = w->pos[k].z;
        if (k == 0) {
            w->goal[k].x = -10.0f;
        } else {
            w->goal[k].x = 10.0f;
        }
        w->goal[k].y = -25.0f;
        w->goal[k].z = 0.0f;
        w->start_rot[k][0] = w->rot[k][0];
        w->start_rot[k][1] = w->rot[k][1];
        w->start_rot[k][2] = w->rot[k][2];
        w->goal_rot[k][0] = 0x4000;
        w->goal_rot[k][1] = 0;
        if (w->side[k] == 0) {
            w->goal_rot[k][2] = 0xFFFE0000;
        } else {
            w->goal_rot[k][2] = 0x20000;
        }
    }
}

/* 8C0CE4FC: makes the holding thing's task (list 2, work 0x290; update hold_update, draw hold_draw). Its sides: when the
   play mode is 3 the player with the lower score takes colour 1 and the other colour 0 (a tie: player 2 takes 1); otherwise
   each player in play takes colour 0 and the other side is off. Both ships are taken off the player's control (flags0 bits
   2, 8 and 0x20; the direction bytes masked), the players in play are 3, and the stage flags 0x0A are set. */
void hold_make(void)
{
    HoldWork *w;

    w = task_create(hold_update, hold_draw, 0x290, 2);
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
    stage_state_q.flags[6] = stage_state_q.flags[6] | 2;
    stage_state_q.flags[6] = stage_state_q.flags[6] | 8;
}
