/* player_update.c: the player's ship: its set-up at a start (player_home), the two ships' pair (its hit values and
   the distance check, player_pair_q and its task), the update (player_update_q), the firing (player_fire_q) and the
   ship's creation (player_create_q). NOTES.md, "Running it" and "The game's top level". */
#include "sdk.h"
#include "ikmath.h"
#include "game.h"
#include "task.h"
#include "script.h"
#include "sound.h"
#include "demo.h"
#include "motion.h"
#include "ship_fx.h"
#include "rank_task.h"
#include "player_update.h"

Player *ships_q[2];                 /* 8C1E7E88: the ships' work, by player (player_create_q) */

/* 8C087A00: the ship's home place: x -12.5 for player 0, 12.5 for player 1; y -40; z 0 */
void player_home(Player *w)
{
    w->pos[0] = w->pl == 0 ? -12.5f : 12.5f;
    w->pos[1] = -40.0f;
    w->pos[2] = 0.0f;
}

extern Sint32 FUN_8c08b1e4(NJS_POINT3 *p);      /* 8C08B1E4: not 0 when the point is in something (the shot's probe, shot.c) */

/* 8C087A38: the ship's update (task on list 2), by its state. 0 starts it: its flags, its set-up (the glow, the motion,
   the counters and the roll cleared, its side's flags), and on to 1. 1 brings it in: the angle runs to 0x4000 in
   steps of 0x180, the ship rising from y -40 to -15 by its sine at x -12.5 (player 1: 12.5); then it is clear to
   fly (2). 2 flies it: the blink counts down; unless the ship is not to be hit (flags bit 8) and while its hit
   probe (+0xA4) finds something, the ship bursts (ship_burst, the sound, back to its home, a life gone: the
   power gauge, the stage's flags of an ended game), state 3; else player_move and the motion. 3 waits 60
   frames out: then with a life left (or in the demo) it starts again (0), else its game ends (stage_rank_end),
   state 4. At the end of each frame: its change, the hit values cleared, the two guns' places */
void player_update_q(Player *w)
{
    NJS_POINT3 probe;
    Float s;
    Sint32 bit;

    if (w->pl == 0 && stage_state_q.unk_54 != 0)
        demo_input(w->pl);
    if (w->counter != 0) {
        w->counter = w->counter + 1;
        if (w->counter > 4)
            w->counter = 0;
    }
    if (w->timer != 0)
        w->timer = w->timer - 1;
    w->d_pos[0] = w->pos[0];
    w->d_pos[1] = w->pos[1];
    if (w->state == 0) {
        w->flags1 = w->flags1 & 0xDB;
        w->flags1 = w->flags1 | 0x18;
        charge_create(w->pl);
        w->blink = 200;
        w->frame = motion_last(w->model, 1);
        w->motion = 1;
        w->motion_flags = 0;
        w->fire_delay = 0;
        w->fire_wait = 0;
        w->fire_alt = 0;
        w->counter = 0;
        w->fire_req = 0;
        w->b2_timer = 0;
        w->b1_timer = 0;
        w->buttons = 0;
        w->latch = 0;
        w->b2_released = 0;
        w->roll = 0;
        w->unk_20 = 0;
        w->unk_2c = 0;
        w->bank_in = 0.0f;
        player_mode_set(w);
        w->heading = 0;
        w->unk_80[2] = 0;
        w->unk_80[1] = 0;
        w->entry_wait = 1;
        w->state = w->state + 1;
        chain_reset(w->pl);
        w->angle = 0;
        ships_q[w->pl]->flags1 = ships_q[w->pl]->flags1 | 1;
        ships_q[w->pl]->flags1 = ships_q[w->pl]->flags1 | 2;
        player_clear_input(w->pl);
    } else {
        if (w->state == 1) {
            stage_state_q.flags[6] = stage_state_q.flags[6] | 2;
            if (w->angle < 0x4000) {
                w->angle = w->angle + 0x180;
                s = njSin(w->angle);
                w->pos[0] = w->pl == 0 ? -12.5f : 12.5f;
                w->pos[1] = s * -15.0f + (1.0f - s) * -40.0f;
                w->pos[2] = 0.0f;
                if (w->angle >= 0x4000) {
                    w->pos[0] = w->pl == 0 ? -12.5f : 12.5f;
                    w->pos[1] = -15.0f;
                    w->pos[2] = 0.0f;
                    w->unk_20 = 0;
                    w->flags1 = w->flags1 & 0xEF;
                    ships_q[w->pl]->flags1 = ships_q[w->pl]->flags1 & 0xFC;
                    w->state = w->state + 1;
                }
            }
        } else if (w->state != 2) {
            if (w->state == 3) {
                w->out_count = w->out_count + 1;
                if (w->out_count >= 60) {
                    if (g_attract_q != 0 || (DAT_8c174e40 != 0 && g_mode_prev == 6))
                        stage_state_q.unk_02[(Uint8)w->pl] = stage_state_q.unk_02[(Uint8)w->pl] + 1;
                    if (stage_state_q.unk_02[(Uint8)w->pl] == 0) {
                        stage_state_q.flags[4] = stage_state_q.flags[4] & ~(1 << w->pl);
                        stage_rank_end(w->pl);
                        w->state = 4;
                    } else {
                        stage_state_q.unk_02[(Uint8)w->pl] = stage_state_q.unk_02[(Uint8)w->pl] - 1;
                        w->state = 0;
                    }
                }
            }
            goto end;
        }
        if (w->blink != 0) {
            w->blink = w->blink - 1;
            if (w->blink == 0)
                w->flags1 = w->flags1 & 0xF7;
        }
        probe.x = w->pos[0];
        probe.y = w->pos[1] + 0.25f;
        probe.z = w->pos[2];
        if (((w->flags1 | w->flags0) & 8) == 0 && (w->entry_wait == 0 || FUN_8c08b1e4(&probe) != 0)) {
            ship_burst(w);
            snd_midi_play((NJS_POINT3 *)w->pos, 0x12);
            player_home(w);
            w->out_count = 0;
            w->flags1 = w->flags1 | 4;
            power_sub(w->pl, 0x78);
            if (stage_state_q.unk_02[(Uint8)w->pl] == 0) {
                stage_state_q.flags[4] = stage_state_q.flags[4] | (1 << w->pl);
                DAT_8c174e4c = DAT_8c174e4c & ~(1 << w->pl);
                DAT_8c174e54 = DAT_8c174e54 | (1 << w->pl);
                DAT_8c174e34 = DAT_8c174e34 | (1 << w->pl);
            }
            w->state = 3;
            stage_state_q.flags[6] = stage_state_q.flags[6] | 4;
        } else {
            player_move(w);
            motion_step(w->motion_flags, w->model, w->motion, &w->frame, w->speed);
        }
    }
end:
    w->d_pos[0] = w->pos[0] - w->d_pos[0];
    w->d_pos[1] = w->pos[1] - w->d_pos[1];
    w->hit[1] = 0.0f;
    w->hit[0] = 0.0f;
    w->gun_l.x = w->pos[0] - 1.25f;
    w->gun_r.x = w->pos[0] + 1.25f;
    w->gun_r.y = w->gun_l.y = w->pos[1] + 1.0f;
    w->gun_r.z = w->gun_l.z = w->pos[2];
}

/* 8C087F00: the pair of ships, as a task on list 5: while both are in the game and their distance is under 6.25,
   each gets the hit values (player_hit_set) of the direction to the other: a length a quarter of the overlap, and
   the angle */
void player_pair_q(void)
{
    Player *a = ships_q[0];
    Player *b = ships_q[1];
    NJS_POINT3 out;
    Float dx, dy, d2, len;
    Angle ang;

    if (a->state == 4 || b->state == 4)
        return;
    dx = a->pos[0] - b->pos[0];
    dy = a->pos[1] - b->pos[1];
    d2 = dx * dx + dy * dy;
    if (d2 < 39.0625f) {
        len = njSqrt(39.0625f - d2) * 0.25f;
        ang = (Angle)(atan2f(-(a->pos[0] - b->pos[0]), a->pos[1] - b->pos[1]) * 10430.381f);
        polar_point(len, ang, &out);
        player_hit_set(0, out.x, out.y);
        ang = (Angle)(atan2f(-(b->pos[0] - a->pos[0]), b->pos[1] - a->pos[1]) * 10430.381f);
        polar_point(len, ang, &out);
        player_hit_set(1, out.x, out.y);
    }
}

/* 8C088004: the pair's task (list 5, no draw, its work size 0) */
void player_pair_create(void)
{
    Uint8 *w = task_create((void (*)(void *))player_pair_q, 0, 0, 5);

    w[-0x18] = 200;
}

extern Uint8 DAT_8c1e7e84[];            /* per player, 2 bytes apart: the pad's direction bits (1 and 2: up and down, 4 and 8: right and left) */
extern Uint8 DAT_8c1e7e85[];            /* the same, the next byte: 0x40 fire */
void FUN_8c089ac4(Sint32 pl);           /* 8C089AC4 */

/* 8C0877B4: a ship's movement (its update when it is not coming in or going out): the bank rises while a
   direction is held and falls when not; the pad is read (player_input_q) unless the demo's; the speed from the
   directions (the pad's left and right move it along x and drive the spin, its drift); the place plus the hit
   values; the clamp to the screen (unless flag bit 0x10); the roll (a spin of 0x400 a frame, its sides and end);
   the fire (player_fire_q) when no roll runs */
void player_move(Player *w)
{
    Uint8 bits;
    Float ex = 0.0f, ey = 0.0f;

    if (((w->flags1 | w->flags0) & 0x20) == 0) {
        if (w->bank_in < 1.55f) {
            w->bank_in = w->bank_in + 0.31f;
            w->bank = (w->bank_in * 5.25f) / 1.55f;
        }
    } else {
        if (w->bank_in > 0.0f) {
            w->bank_in = w->bank_in - 0.31f;
            w->bank = (w->bank_in * 5.25f) / 1.55f;
        }
    }
    if (stage_state_q.unk_54 == 0)          /* (the demonstration's stream, all 32 bits of the pointer: 8C1E7D78) */
        player_input_q(w);
    bits = DAT_8c1e7e84[2 * w->pl];
    if ((bits & 1) != 0)
        ey = w->move_speed;
    else if ((bits & 2) != 0)
        ey = -w->move_speed;
    if ((bits & 4) != 0) {
        w->unk_2c = w->unk_2c + 0x300;
        ex = -w->move_speed;
    } else if ((bits & 8) != 0) {
        ex = w->move_speed;
        w->unk_2c = w->unk_2c - 0x300;
    }
    w->pos[0] = w->pos[0] + (ex + w->hit[0]);
    w->pos[1] = w->pos[1] + (ey + w->hit[1]);
    w->unk_2c = w->unk_2c - (w->unk_2c >> 3);
    if (((w->flags1 | w->flags0) & 0x10) == 0) {
        if (w->pos[0] < -25.0f)
            w->pos[0] = -25.0f;
        else if (w->pos[0] > 25.0f)
            w->pos[0] = 25.0f;
        if (w->pos[1] < -35.0f)
            w->pos[1] = -35.0f;
        else if (w->pos[1] > 35.0f)
            w->pos[1] = 35.0f;
    }
    if ((DAT_8c1e7e85[2 * w->pl] & 0x40) != 0)
        w->fire_req = 1;
    if (w->roll == 0) {
        player_fire_q(w);
    } else {
        w->roll = w->roll + 0x400;
        if (w->roll == 0x2400) {
            w->side = w->side ^ 1;
            player_mode_set(w);
            FUN_8c089ac4(w->pl);
        }
        if (w->roll == 0x3C00)
            *((Uint8 *)ships_q[w->pl] + 1) = *((Uint8 *)ships_q[w->pl] + 1) & 0xDF;
        if (w->roll == 0x4000) {
            w->unk_20 = 0;
            w->roll = 0;
        } else {
            Float s = njSin(w->roll);
            w->unk_20 = (Sint32)(s * (Float)w->unk_28 + (Float)w->unk_24 * (1.0f - s));
        }
    }
    w->heading = w->unk_2c + w->unk_20;
}

extern Uint8 DAT_8c1e7d24[];            /* the stage's per-player power gauge (stage_state_q's first bytes), 10 a shot */
extern Uint32 DAT_8c0e02ec[];           /* the shot's two words (8C0E02EC, constant data) */
extern Uint32 DAT_8c0e02bc[];           /* the four words of the shots' table, by how many were taken (8C0E02BC) */
void FUN_8c089860();                    /* 8C089860 */
void FUN_8c0872e8();                    /* 8C0872E8 */
void FUN_8c0894cc(Float speed, Uint8 pl, Uint32 kind, Float *pos, Sint32 heading);   /* 8C0894CC: laser_create */
void shot_create_q(Sint32 pl, Sint32 kind, Float *pos, Float *vel, Sint32 n);   /* 8C088A08 (the shot file's) */
void FUN_8c08e598();                    /* 8C08E598: the shot's effect (the flags, the object, the table) */

/* 8C08742C: the ship's shots. The fire waits for its delay (+0x11, 0xF after a shot); a fire request (+7) makes the
   shot's sound and takes 10 of the power gauge for each shot the gauge pays (9 or more); the shots are one at the
   ship's middle (its kind, after the first, the pair from the two places at its sides): a shot every 6 frames
   (or every 2 for the pair), and the pattern of the next one. The ship's roll (+0x1E) starts with the fire
   pressed in a special. Its flags and +0x9E are set on the way */
void player_fire_q(Player *w)
{
    Float pos[3];
    Float vel[3];
    Uint32 local[2];
    Uint32 flags;
    Uint8 kind;
    Uint8 bits;
    Uint32 i;

    if (w->fire_delay == 0) {
        if (w->fire_req != 0) {
            if (DAT_8c1e7d24[w->pl] > 9) {
                kind = (w->mode & 0x10) == 0 ? 1 : 2;
                w->frame = 0.0f;
                FUN_8c089860(w->pl, 0);
                if (DAT_8c1e7d24[w->pl] > 0x13)
                    FUN_8c089860(w->pl, 1);
                FUN_8c0872e8(w->pl);
                for (i = 0; DAT_8c1e7d24[w->pl] > 9; i++) {
                    FUN_8c0894cc(0.5f, w->pl, kind, w->pos, DAT_8c0e02bc[i]);
                    power_sub(w->pl, 10);
                }
                w->fire_wait = 0xF;
                w->fire_delay = 0xF;
                snd_shot_play((NJS_POINT3 *)w->pos, 2);
                w->fired2 = 1;
            }
            w->fire_req = 0;
        }
    } else {
        w->fire_delay = w->fire_delay - 1;
    }
    bits = DAT_8c1e7e84[2 * w->pl];
    if ((DAT_8c1e7e85[2 * w->pl] & 0x20) == 0) {
        if ((bits & 0x10) == 0 || w->fire_wait != 0) {
            if ((bits & 0x10) == 0 && w->fire_alt != 0) {
                if (w->fire_wait < 5)
                    w->fire_wait = 0;
                else
                    w->fire_wait = w->fire_wait - 4;
                w->fire_alt = 0;
            }
            if (w->fire_wait != 0)
                w->fire_wait = w->fire_wait - 1;
        } else {
            kind = 1;
            w->fired2 = 1;
            if ((w->mode & 0x10) != 0)
                kind = 2;
            if (w->fire_alt == 0) {
                pos[0] = w->pos[0];
                pos[1] = w->pos[1] + 4.5f;
                pos[2] = w->pos[2];
                vel[0] = 0.0f;
                vel[1] = 3.0f;
                vel[2] = 0.0f;
                shot_create_q(w->pl, kind, pos, vel, 0);
                w->fire_wait = 6;
                w->fire_alt = 1;
            } else {
                pos[0] = w->pos[0] - 1.25f;
                pos[1] = w->pos[1] + 4.5f;
                pos[2] = w->pos[2];
                vel[0] = 0.0f;
                vel[1] = 3.0f;
                vel[2] = 0.0f;
                shot_create_q(w->pl, kind, pos, vel, 1);
                pos[0] = w->pos[0] + 1.25f;
                shot_create_q(w->pl, kind, pos, vel, 1);
                w->fire_wait = 2;
            }
            local[0] = DAT_8c0e02ec[0];
            local[1] = DAT_8c0e02ec[1];
            flags = w->side == 0 ? 0x870000 : 0x840000;
            FUN_8c08e598(0x80, flags | 0x1000000, w, &w->gun_l, local, 0);
            FUN_8c08e598(0x80, flags | 0x1000000, w, &w->gun_r, local, 0);
            snd_shot_play((NJS_POINT3 *)w->pos, 3);
        }
    } else {
        w->roll = w->roll + 0x800;
        w->unk_24 = 0;
        *((Uint8 *)ships_q[w->pl] + 1) = *((Uint8 *)ships_q[w->pl] + 1) | 0x20;
        w->timer = 4;
        if (w->side == 0)
            w->unk_28 = (Sint32)0xFFFF0000;
        else
            w->unk_28 = 0x10000;
        w->mode = 0x73;
        snd_shot_play((NJS_POINT3 *)w->pos, 4);
    }
}

extern Uint8 DAT_8c0e0310[];            /* 8C0E0310: the ship part's table (constant data) */
extern void FUN_8c08a394(void *p, Sint32 flags, Sint32 a, Sint32 b, void *table, void *c);   /* 8C08A394: an object's set-up */

/* 8C088294: makes the ship of player pl (task update/draw 8C087A38/8C086F60, work 0x134, list 2, state 200 in the header):
   its model (bank 1, model pl), flags 7, its state (4 when the player is not in the game, 2 when the stage has not
   begun in the scene 6, else 0), the motion and the counters cleared, speeds 1.0 and 0.5, its home place, its two
   parts (the second one's table at +0xDC), its side from the stage's, and into ships_q. Clears the player's input */
void player_create_q(Sint32 pl)
{
    Player *w = task_create((void (*)(void *))player_update_q, (void (*)(void *))player_draw_q, 0x134, 2);

    if (w != 0) {
        ((Uint8 *)w)[-0x18] = 200;
        w->pl = pl;
        w->model = ((Uint8)pl == 0) ? 0x10000 : 0x10001;
        w->flags0 = 0;
        w->flags1 = 7;
        if ((DAT_8c174e4c & (1 << pl)) == 0) {
            w->state = 4;
            stage_state_q.unk_02[(Uint8)w->pl] = 0;
        } else if (g_mode_prev == 6 && stage_state_q.section == 0) {
            w->state = 2;
        } else {
            w->state = 0;
        }
        w->frame = motion_last(w->model, 1);
        w->motion = 1;
        w->motion_flags = 0;
        w->speed = 1.0f;
        w->fired2 = 0;
        w->timer = 0;
        w->blink = 0;
        w->fire_delay = 0;
        w->fire_wait = 0;
        w->fire_alt = 0;
        w->counter = 0;
        w->fire_req = 0;
        w->b2_timer = 0;
        w->b1_timer = 0;
        w->buttons = 0;
        w->latch = 0;
        w->b2_released = 0;
        w->roll = 0;
        w->unk_20 = 0;
        w->bank_in = 0.0f;
        w->rot_z = 0;
        w->unk_2c = 0;
        w->move_speed = 0.5f;
        player_home(w);
        w->unk_80[0] = 0;
        w->hit[1] = 0.0f;
        w->hit[0] = 0.0f;
        w->unk_74 = 0.0f;
        w->d_pos[1] = 0.0f;
        w->d_pos[0] = 0.0f;
        w->heading = 0;
        w->unk_80[2] = 0;
        w->unk_80[1] = 0;
        FUN_8c08a394(w->part_a, 0x60, 1, 10, 0, DAT_8c0e0310);
        w->unk_dc[0] = 0.0f;
        w->unk_dc[1] = 0.0f;
        w->unk_dc[2] = 0.5f;
        w->bank = 0.0f;
        w->flags_ec = 0x81;
        w->unk_f0 = w->unk_dc;
        FUN_8c08a394(w->part_b, 1, 1, 1, &w->flags_ec, 0);
        w->side = stage_state_q.unk_02[2 + (Uint8)w->pl];
        player_mode_set(w);
        ships_q[(Uint8)w->pl] = w;
    }
    player_clear_input(w->pl);
}
