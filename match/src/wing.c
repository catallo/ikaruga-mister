/* wing.c: the wings. A wing is a piece that goes with each ship (its work is Wing, wing.h). wing_setup makes its
   flares and its start and goal; wing_place swings it from its start to its goal by the progress (an angle; at
   0x8000 and on it is at the goal); wing_draw_one draws it at its place with the ship's model when the ship is
   in the game. wing_follow keeps its start on the ship while the ship moves; wing_spread turns it out and sets its
   goal at frame 60; wing_stow sends it back to the ship; wing_fly turns it, makes its charge wave at frame 8 (32 for
   the other colour) and its burst at frame 32, and moves its goal down by the drift. */
#include "sdk.h"
#include "task.h"
#include "ikmath.h"
#include "aim.h"
#include "script.h"
#include "player_update.h"
#include "sound.h"
#include "wing.h"
#include "ship_fx.h"
#include "ship_pair_rise.h"

extern Float DAT_8c0e7378[8];          /* 8C0E7378: the setup's table: three floats for each colour (the goal's
                                          place), then the goal's z angle for each colour (words 6, 7) */
extern Float DAT_8c0e7398[8];          /* 8C0E7398: the stow's table, the same shape */

/* 8C0A003C: wing i's model, drawn at its place and angles when the wing is on; the ship's model too, when the
   ship is in the game (state 2 or less) and not hidden */
void wing_draw_one(Sint32 i, Wing *w)
{
    Player *p;

    if (w->side[i] >= 0) {
        njPushMatrixEx();
        njTranslate(0, w->pos[i].x, w->pos[i].y, w->pos[i].z - (Float)DAT_8c1e7e90->dist);
        njRotateX(0, w->rot[i][0]);
        njRotateY(0, w->rot[i][1]);
        njRotateZ(0, w->rot[i][2]);
        njGetMatrix(&w->matrix[i]);
        p = ships_q[i];
        if (p->state < 3 && (p->flags0 & 4) != 0) {
            player_model_draw(p);
        }
        njPopMatrixEx();
    }
}

/* 8C0A0124: the task's draw: both wings */
void wing_draw(Wing *w)
{
    wing_draw_one(0, w);
    wing_draw_one(1, w);
}

/* 8C0A0144: wing i's place and angles: while the progress is under 0x8000 they are blended from the start to the
   goal (aim_lerp, by the progress); from 0x8000 on they are the goal's */
void wing_place(Uint32 i, Wing *w)
{
    Float ra[3], rb[3], ro[3];
    Sint32 k;

    if (w->side[i] >= 0) {
        if (w->progress < 0x8000) {
            aim_lerp((Float *)&w->pos[i], (Float *)&w->start[i], (Float *)&w->goal[i], w->progress);
            for (k = 0; k < 3; k++) {
                ra[k] = (Float)w->start_rot[i][k];
                rb[k] = (Float)w->goal_rot[i][k];
            }
            aim_lerp(ro, ra, rb, w->progress);
            for (k = 0; k < 3; k++) {
                w->rot[i][k] = (Sint32)ro[k];
            }
        } else {
            w->pos[i] = w->goal[i];
            for (k = 0; k < 3; k++) {
                w->rot[i][k] = w->goal_rot[i][k];
            }
        }
    }
}

/* 8C0A02C4: both wings' places; 1 when the progress has reached 0x8000 */
Sint32 wing_place_all(Wing *w)
{
    wing_place(0, w);
    wing_place(1, w);
    return w->progress > 0x7fff;
}

/* 8C0A02F4: a charge wave at a place and angles (the spec below: 31 segments, its radius shrinks, the alpha is
   full from the start); the colour is in the sprite. Returns the wave */
Wave *wing_wave_a(Uint32 colour, Float *pos, Sint32 *rot)
{
    Float scale[2];
    Float factor[2];
    WaveSpec spec;

    scale[0] = 1.0f;
    scale[1] = 1.0f;
    factor[0] = 1.05f;
    factor[1] = 1.05f;
    spec.pos = pos;
    spec.rot = rot;
    spec.scale = scale;
    spec.factor = factor;
    spec.r1 = 0x41a00000;
    spec.dr1 = 0xbf555555;
    spec.r2 = 0x41a00000;
    spec.dr2 = 0;
    spec.v = 0x3f800000;
    spec.dv = 0;
    spec.sprite = (colour & 0xff) << 16 | 0x1800000;
    spec.flags = 3;
    spec.step = 10;
    spec.alpha = 0;
    spec.duration = 0;
    return wave_create(&spec, 0x1f);
}

/* 8C0A03A4: the burst's wave at a place and angles (31 segments, growing, its alpha steps down from frame 50) */
void wing_wave_b(Uint32 colour, Float *pos, Sint32 *rot)
{
    Float scale[2];
    Float factor[2];
    WaveSpec spec;

    scale[0] = 1.0f;
    scale[1] = 1.0f;
    factor[0] = 1.0f;
    factor[1] = 1.0f;
    spec.pos = pos;
    spec.rot = rot;
    spec.scale = scale;
    spec.factor = factor;
    spec.r1 = 0;
    spec.dr1 = 0x3f900000;
    spec.r2 = 0x41a00000;
    spec.dr2 = 0x3f600000;
    spec.v = 0x3f000000;
    spec.dv = 0x3c23d70a;
    spec.sprite = (colour & 0xff) << 16 | 0x1800000;
    spec.flags = 1;
    spec.step = 0xfff8;
    spec.alpha = 0xff;
    spec.duration = 0x32;
    wave_create(&spec, 0x1f);
}

/* 8C0A0468: wing i's setup: two flares at its matrix (the first with the hold of 30 frames for colour 0, the second
   for the other side), its start and angles from the ship (the ship's place, its angles with +0x4000 on x), its goal
   (from the table by colour), and the ship is hidden (flag 4: the wing draws it) */
void wing_setup(Uint32 i, Wing *w)
{
    Player *p;
    Uint16 hold;
    Sint8 side;
    Sint32 s;

    side = w->side[i];
    if (side >= 0) {
        hold = (side == 0) ? 0x1e : 0;
        w->flare_a[i] = flare_create(0.0f, w, w->matrix[i], (i & 0xff) << 7, hold);
        w->flare_b[i] = flare_create(0.0f, w, w->matrix[i], ((i & 0xff) << 7) | 1, hold);
        p = ships_q[i];
        w->pos[i].x = p->pos[0];
        w->pos[i].y = p->pos[1];
        w->pos[i].z = p->pos[2];
        w->start[i] = w->pos[i];
        s = side;
        w->goal[i].x = DAT_8c0e7378[s * 3];
        w->goal[i].y = DAT_8c0e7378[s * 3 + 1];
        w->goal[i].z = DAT_8c0e7378[s * 3 + 2];
        w->rot[i][0] = p->unk_80[1] + 0x4000;
        w->rot[i][1] = p->unk_80[2];
        w->rot[i][2] = p->heading;
        w->start_rot[i][0] = w->rot[i][0];
        w->start_rot[i][1] = w->rot[i][1];
        w->start_rot[i][2] = w->rot[i][2];
        w->goal_rot[i][0] = -0x3800;
        w->goal_rot[i][1] = 0x1100;
        w->goal_rot[i][2] = ((Sint32 *)DAT_8c0e7378)[6 + s];
    }
    ships_q[i]->flags0 = ships_q[i]->flags0 | 4;
}

/* 8C0A069C: while the ship is moving (its move speed over 0) the wing's start is the ship's place, and the speed
   falls by 0.025 a frame (to 0) */
void wing_follow(Uint32 i, Wing *w)
{
    Player *p;

    if (w->side[i] >= 0) {
        p = ships_q[i];
        if (p->move_speed > 0.0f) {
            w->start[i].x = p->pos[0];
            w->start[i].y = p->pos[1];
            w->start[i].z = p->pos[2];
            p->move_speed = p->move_speed - 0.025f;
            if (p->move_speed <= 0.0f) {
                p->move_speed = 0.0f;
            }
        }
    }
}

/* 8C0A0718: the wing goes back to its ship: start at its place, goal from the stow table by colour, the angles
   to (0x1000, 0, the table's z); both its flares go on a state */
void wing_stow(Uint32 i, Wing *w)
{
    Sint8 side;
    Sint32 s;

    side = w->side[i];
    if (side >= 0) {
        s = side;
        w->start[i] = w->pos[i];
        w->goal[i].x = DAT_8c0e7398[s * 3];
        w->goal[i].y = DAT_8c0e7398[s * 3 + 1];
        w->goal[i].z = DAT_8c0e7398[s * 3 + 2];
        w->start_rot[i][0] = w->rot[i][0];
        w->start_rot[i][1] = w->rot[i][1];
        w->start_rot[i][2] = w->rot[i][2];
        w->goal_rot[i][0] = 0x1000;
        w->goal_rot[i][1] = 0;
        w->goal_rot[i][2] = ((Sint32 *)DAT_8c0e7398)[6 + s];
        w->flare_a[i]->state = w->flare_a[i]->state + 1;
        w->flare_b[i]->state = w->flare_b[i]->state + 1;
    }
}

/* 8C0A088C: the wing's turn and its waves: its start and goal turn each frame by the colour's direction; at frame 8
   (32 for colour 1) its charge wave is made, at frame 32 the burst: the charge wave ends, both flares go on, and
   the sound 0x11 plays; past progress 0x6000 the goal's x turns and its y goes down by the drift */
void wing_fly(Uint32 i, Wing *w)
{
    Sint8 side;
    Sint16 base;
    Sint32 step;
    Uint32 colour;
    Sint32 zero_a[3];
    Sint32 zero_b[3];

    side = w->side[i];
    if (side >= 0) {
        if (side == 0) {
            base = 0;
            step = 0x20;
        } else {
            base = 0x1e;
            step = -0x20;
        }
        w->start_rot[i][2] = w->start_rot[i][2] - step;
        if (side == 0) {
            w->goal_rot[i][2] = w->goal_rot[i][2] - 0x200;
        } else {
            w->goal_rot[i][2] = w->goal_rot[i][2] + 0x200;
        }
        if (w->frame == base + 8) {
            colour = 0;
            if (ships_q[i]->side != 0) {
                colour = 4;
            }
            zero_a[0] = 0;
            zero_a[1] = 0;
            zero_a[2] = 0;
            w->wave[i] = wing_wave_a(colour, (Float *)&w->pt[i], zero_a);
        } else if (w->frame == base + 0x20) {
            colour = 0;
            if (ships_q[i]->side != 0) {
                colour = 4;
            }
            zero_b[0] = 0;
            zero_b[1] = 0;
            zero_b[2] = 0;
            wing_wave_b(colour, (Float *)&w->pt[i], zero_b);
            task_end(w->wave[i]);
            w->flare_a[i]->state = w->flare_a[i]->state + 1;
            w->flare_b[i]->state = w->flare_b[i]->state + 1;
            snd_midi_play(0, 0x11);
        }
        if (w->progress > 0x6000) {
            if (side == 0) {
                w->goal_rot[i][0] = w->goal_rot[i][0] + 0x80;
            } else {
                w->goal_rot[i][0] = w->goal_rot[i][0] - 0x80;
            }
        }
        w->goal[i].y = w->goal[i].y + w->drift;
    }
}

/* 8C0A0A54: the wing spreads out: its angle z turns by 0x200 a frame (the other way for colour 1), its angle x
   rises by 0x80 up to 0x4000, its place goes up by the drift; at frame 60 its start is its place and its goal the
   place (-10 or 10 in x, -12.5 in y) with the angles (0x4000, 0, and 0xFFFC0000 or 0x40000 by colour) */
void wing_spread(Uint32 i, Wing *w)
{
    Sint8 side;
    Sint32 s;

    side = w->side[i];
    if (side >= 0) {
        if (side == 0) {
            w->rot[i][2] = w->rot[i][2] - 0x200;
        } else {
            w->rot[i][2] = w->rot[i][2] + 0x200;
        }
        if (w->rot[i][0] < 0x4000) {
            w->rot[i][0] = w->rot[i][0] + 0x80;
        }
        w->pos[i].y = w->pos[i].y + w->drift;
        if (w->frame == 0x3c) {
            w->start[i] = w->pos[i];
            if (i == 0) {
                w->goal[i].x = -10.0f;
            } else {
                w->goal[i].x = 10.0f;
            }
            w->goal[i].y = -12.5f;
            w->goal[i].z = 0.0f;
            w->start_rot[i][0] = w->rot[i][0];
            w->start_rot[i][1] = w->rot[i][1];
            w->start_rot[i][2] = w->rot[i][2];
            w->goal_rot[i][0] = 0x4000;
            w->goal_rot[i][1] = 0;
            s = side;
            if (s == 0) {
                w->goal_rot[i][2] = 0xfffc0000;
            } else {
                w->goal_rot[i][2] = 0x40000;
            }
        }
    }
}

extern Float DAT_8c0e73b8[3];          /* 8C0E73B8: the point each wing's matrix is applied to (njCalcPointEx) */

/* 8C0A0BA0: the wings' task update, a state machine (w->state, w->frame counts the frames in a state):
   0 waits 22 frames, then sets both wings up; 1 swings them out (the goal angle z turns, the progress +0xC0 a frame), and when done frees
   both ships' input; 2 turns them for 50 frames, then stows them; 3 flies them (progress +0x180, the sound speed
   reset at frame 32); 4 spreads them for 60 frames; 5 turns the start angle z and lifts the start by the drift, the progress +0x100; 6 waits for the flares to end (making
   a charge at the ship's place first), then gives the ships back and ends the task. Every frame that has not ended
   the task ends by putting each wing's point at its matrix (njCalcPointEx) and counting the frame */
void wing_update(Wing *w)
{
    NJS_POINT3 v;
    Sint32 step;

    switch (w->state) {
    case 0:
        if (w->frame == 0x16) {
            wing_setup(0, w);
            wing_setup(1, w);
            w->progress = 0;
            w->frame = 0;
            w->state = w->state + 1;
        }
        break;
    case 1:
        wing_follow(0, w);
        wing_follow(1, w);
        if (w->side[0] >= 0) {
            if (w->side[0] == 0) {
                step = 0x20;
            } else {
                step = -0x20;
            }
            w->goal_rot[0][2] = w->goal_rot[0][2] - step;
        }
        if (w->side[1] >= 0) {
            if (w->side[1] == 0) {
                step = 0x20;
            } else {
                step = -0x20;
            }
            w->goal_rot[1][2] = w->goal_rot[1][2] - step;
        }
        w->progress = w->progress + 0xc0;
        if (wing_place_all(w) != 0) {
            ships_q[0]->flags0 = ships_q[0]->flags0 | 1;
            ships_q[0]->flags0 = ships_q[0]->flags0 | 2;
            player_clear_input(0);
            ships_q[1]->flags0 = ships_q[1]->flags0 | 1;
            ships_q[1]->flags0 = ships_q[1]->flags0 | 2;
            player_clear_input(1);
            w->frame = 0;
            w->state = w->state + 1;
        }
        break;
    case 2:
        if (w->side[0] >= 0) {
            if (w->side[0] == 0) {
                step = 0x20;
            } else {
                step = -0x20;
            }
            w->rot[0][2] = w->rot[0][2] - step;
        }
        if (w->side[1] >= 0) {
            if (w->side[1] == 0) {
                step = 0x20;
            } else {
                step = -0x20;
            }
            w->rot[1][2] = w->rot[1][2] - step;
        }
        if (w->frame == 0x32) {
            wing_stow(0, w);
            wing_stow(1, w);
            w->progress = 0;
            w->drift = 0.5f;
            w->frame = 0;
            w->state = w->state + 1;
        }
        break;
    case 3:
        w->progress = w->progress + 0x180;
        wing_fly(0, w);
        wing_fly(1, w);
        if (w->frame == 0x20) {
            snd_midi_speed(0, 0, 0);
        }
        if (wing_place_all(w) != 0) {
            w->frame = 0;
            w->state = w->state + 1;
        }
        break;
    case 4:
        wing_spread(0, w);
        wing_spread(1, w);
        if (w->frame == 0x3c) {
            w->progress = 0;
            w->frame = 0;
            w->state = w->state + 1;
        }
        break;
    case 5:
        if (w->side[0] >= 0) {
            if (w->side[0] == 0) {
                step = 0x200;
            } else {
                step = -0x200;
            }
            w->start_rot[0][2] = w->start_rot[0][2] - step;
            w->start[0].y = w->start[0].y + w->drift;
        }
        if (w->side[1] >= 0) {
            if (w->side[1] == 0) {
                step = 0x200;
            } else {
                step = -0x200;
            }
            w->start_rot[1][2] = w->start_rot[1][2] - step;
            w->start[1].y = w->start[1].y + w->drift;
        }
        w->progress = w->progress + 0x100;
        if (wing_place_all(w) != 0) {
            w->state = w->state + 1;
        }
        break;
    case 6:
        if (w->side[0] >= 0 && w->flare_a[0] != 0 && ((Task *)w->flare_a[0] - 1)->dying != 0) {
            ships_q[0]->pos[0] = w->pos[0].x;
            ships_q[0]->pos[1] = w->pos[0].y;
            ships_q[0]->pos[2] = w->pos[0].z;
            charge_create(0);
            w->flare_a[0] = 0;
        }
        if (w->side[1] >= 0 && w->flare_a[1] != 0 && ((Task *)w->flare_a[1] - 1)->dying != 0) {
            ships_q[1]->pos[0] = w->pos[1].x;
            ships_q[1]->pos[1] = w->pos[1].y;
            ships_q[1]->pos[2] = w->pos[1].z;
            charge_create(1);
            w->flare_a[1] = 0;
        }
        if (w->flare_a[0] == 0 && w->flare_a[1] == 0) {
            ships_q[0]->flags0 = ships_q[0]->flags0 & 0xfc;
            player_clear_input(0);
            ships_q[0]->move_speed = 0.5f;
            ships_q[0]->flags0 = ships_q[0]->flags0 & 0xfb;
            ships_q[0]->flags0 = ships_q[0]->flags0 & 0xf7;
            ships_q[0]->flags0 = ships_q[0]->flags0 & 0xdf;
            ships_q[1]->flags0 = (Uint8)(ships_q[1]->flags0 >> 2) << 2;
            player_clear_input(1);
            ships_q[1]->move_speed = 0.5f;
            ships_q[1]->flags0 = ships_q[1]->flags0 & 0xfb;
            ships_q[1]->flags0 = ships_q[1]->flags0 & 0xf7;
            ships_q[1]->flags0 = ships_q[1]->flags0 & 0xdf;
            play_players_q = 0;
            task_end(w);
            return;
        }
        break;
    }
    v = *(NJS_POINT3 *)DAT_8c0e73b8;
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
    w->frame = w->frame + 1;
}
