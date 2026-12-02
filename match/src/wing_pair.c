/* wing_pair.c: the pair of wings of the two ships (wing_pair.h). The task's update (8C0A602C) runs its states; these
   routines are its parts. wing_pair_start takes each ship's place, angles, goal (from the table by colour) and velocity
   at the start; wing_pair_follow moves the place with the ship while the ship moves and makes the flares at the frames
   from the table; wing_pair_frame gives the charge wave, the burst wave and the sound at their frames; wing_pair_ship_apply
   puts the pair's place on the ship and makes its charge. wing_pair_draw draws each ship's matrix and model. */
#include "sdk.h"
#include "task.h"
#include "player.h"
#include "player_update.h"
#include "script.h"
#include "ship_fx.h"
#include "sound.h"
#include "wave_fx.h"
#include "flare_fx.h"
#include "wing_pair.h"

extern Float DAT_8c0e85c0[2][3];       /* 8C0E85C0: each colour's goal place (3 floats) */
extern Sint32 DAT_8c0e85d8[2];         /* 8C0E85D8: each colour's velocity z (16.16: 0x10000, -0x10000) */
extern Sint16 DAT_8c0e85e0[4];         /* 8C0E85E0: the flares' frames (words 2, 3 for colour 0, 1) and holds (words 0, 1) */

/* 8C0A5748: the pair's draw: with the stage's path (its place and angles) each ship's matrix is taken at its place
   (the ship's place, its heading), and its model is drawn when the ship is in the game and not hidden */
void wing_pair_draw(WingPair *w)
{
    StageCam *cam;

    if (w->state != 0) {
        njPushMatrixEx();
        njTranslateEx(&stage_state_q.path_pos);
        njRotateY(0, stage_state_q.path_ang[1]);
        njRotateX(0, stage_state_q.path_ang[0]);
        njRotateZ(0, -stage_state_q.path_extra);
        njRotateY(0, stage_state_q.path_ang[2]);
        cam = DAT_8c1e7e90;
        if (w->side[0] >= 0) {
            njPushMatrixEx();
            njTranslate(0, w->ship_pos[0][0], cam->unk_94 - (Float)cam->dist, -w->ship_pos[0][1]);
            njRotateZ(0, w->ship_ang[0][2]);
            if (ships_q[0]->state < 3 && (ships_q[0]->flags0 & 4) != 0) {
                player_model_draw(ships_q[0]);
            }
            njGetMatrix(&w->matrix[0]);
            njPopMatrixEx();
        }
        if (w->side[1] >= 0) {
            njPushMatrixEx();
            njTranslate(0, w->ship_pos[1][0], cam->unk_94 - (Float)cam->dist, -w->ship_pos[1][1]);
            njRotateZ(0, w->ship_ang[1][2]);
            if (ships_q[1]->state < 3 && (ships_q[1]->flags0 & 4) != 0) {
                player_model_draw(ships_q[1]);
            }
            njGetMatrix(&w->matrix[1]);
            njPopMatrixEx();
        }
        njPopMatrixEx();
    }
}

/* 8C0A58E4: a charge wave at a place and angles (31 segments, its radius shrinks, the alpha is full from the start;
   the place is translated); the colour is in the sprite. Returns the wave */
Wave *wing_pair_wave_a(Uint32 colour, Float *pos, Sint32 *rot)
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
    spec.flags = 7;
    spec.step = 10;
    spec.alpha = 0;
    spec.duration = 0;
    return wave_create(&spec, 0x1f);
}

/* 8C0A5994: the burst's wave at a place and angles (31 segments, growing, its alpha steps down from frame 50; the
   place is translated) */
void wing_pair_wave_b(Uint32 colour, Float *pos, Sint32 *rot)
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
    spec.flags = 5;
    spec.step = 0xfff8;
    spec.alpha = 0xff;
    spec.duration = 0x32;
    wave_create(&spec, 0x1f);
}

/* 8C0A5A58: ship i, when it is on, takes the pair's place (the work's ship place) and its move speed is 0.5, and it makes
   its charge (charge_create). Then its input is cleared (player_clear_input) and its flags0 bits 0x03, 0x04, 0x08 and
   0x20 are cleared */
void wing_pair_ship_apply(Uint32 i, WingPair *w)
{
    Uint8 k = i & 0xff;
    Player *p;

    if (w->side[k] >= 0) {
        p = ships_q[k];
        p->pos[0] = w->ship_pos[k][0];
        p->pos[1] = w->ship_pos[k][1];
        p->pos[2] = w->ship_pos[k][2];
        p->move_speed = 0.5f;
        charge_create(i);
    }
    ships_q[k]->flags0 = ships_q[k]->flags0 & 0xfc;
    player_clear_input(i);
    ships_q[k]->flags0 = ships_q[k]->flags0 & 0xfb;
    ships_q[k]->flags0 = ships_q[k]->flags0 & 0xf7;
    ships_q[k]->flags0 = ships_q[k]->flags0 & 0xdf;
}

/* 8C0A5B18: ship i's frame in the pair: at the frame its colour's table gives less 7 its first flare's state goes up
   and its second's; at one after it the charge wave is made (the ship's colour; the place and angles of the path);
   at 25 after it the burst is made, the charge ended, sound 0x10C and both flares' states go up */
void wing_pair_frame(Uint32 i, WingPair *w)
{
    Uint8 k;
    Sint8 side;
    Uint32 frame_at;
    Uint32 colour;
    Sint32 rot_a[3];
    Sint32 rot_b[3];
    Uint32 frame;

    k = i & 0xff;
    side = w->side[k];
    if (side >= 0) {
        if (side == 0) {
            frame_at = 0x15e;
        } else {
            frame_at = 0x195;
        }
        frame = (Uint16)w->frame;
        if (frame == frame_at - 7) {
            w->flare_a[k]->state = w->flare_a[k]->state + 1;
            w->flare_b[k]->state = w->flare_b[k]->state + 1;
        } else if (frame == frame_at + 1) {
            if (side == 0) {
                rot_a[0] = 0x4000;
            } else {
                rot_a[0] = 0x2000;
            }
            rot_a[1] = stage_state_q.path_ang[1];
            rot_a[2] = stage_state_q.path_ang[2];
            if (ships_q[k]->side == 0) {
                colour = 0;
            } else {
                colour = 4;
            }
            w->wave[k] = wing_pair_wave_a(colour, w->wave_pos[k], rot_a);
        } else if (frame == frame_at + 0x19) {
            if (side == 0) {
                rot_b[0] = 0x3000;
            } else {
                rot_b[0] = 0x4000;
            }
            rot_b[1] = stage_state_q.path_ang[1];
            rot_b[2] = stage_state_q.path_ang[2];
            if (ships_q[k]->side == 0) {
                colour = 0;
            } else {
                colour = 4;
            }
            wing_pair_wave_b(colour, w->wave_pos[k], rot_b);
            task_end(w->wave[k]);
            snd_midi_play(0, 0x10c);
            w->flare_a[k]->state = w->flare_a[k]->state + 1;
            w->flare_b[k]->state = w->flare_b[k]->state + 1;
        }
    }
}

/* 8C0A5CD0: ship i's start in the pair, when it is on: its place and angles are the ship's, its goal is the table's
   for its colour, its velocity is zero in x and y and the table's in z, and the flares' and waves' places are kept */
void wing_pair_start(Uint32 i, WingPair *w)
{
    Uint8 k = i & 0xff;
    Sint8 side;
    Player *p;

    side = w->side[k];
    if (side >= 0) {
        p = ships_q[k];
        w->place[k][0] = p->pos[0];
        w->place[k][1] = p->pos[1];
        w->place[k][2] = p->pos[2];
        w->ang[k][0] = p->unk_80[1];
        w->ang[k][1] = p->unk_80[2];
        w->ang[k][2] = p->heading;
        w->goal[k][0] = DAT_8c0e85c0[side][0];
        w->goal[k][1] = DAT_8c0e85c0[side][1];
        w->goal[k][2] = DAT_8c0e85c0[side][2];
        w->vel[k][0] = 0;
        w->vel[k][1] = 0;
        w->vel[k][2] = DAT_8c0e85d8[side];
    }
}

/* 8C0A5DE4: ship i follows its ship while the ship's move speed is over 0 (the place and angles are the ship's, and the
   speed falls 0.025 a frame to 0); at the frame the table gives for its colour (flares' hold from the table too) its two
   flares are made at its matrix (glow 0.05) */
void wing_pair_follow(Uint32 i, WingPair *w)
{
    Uint8 k = i & 0xff;
    Sint16 tbl[4];
    Sint8 side;
    Player *p;

    tbl[2] = DAT_8c0e85e0[0];
    tbl[3] = DAT_8c0e85e0[1];
    tbl[0] = DAT_8c0e85e0[2];
    tbl[1] = DAT_8c0e85e0[3];
    if (w->side[k] >= 0) {
        p = ships_q[k];
        if (p->move_speed > 0.0f) {
            w->place[k][0] = p->pos[0];
            w->place[k][1] = p->pos[1];
            w->place[k][2] = p->pos[2];
            w->ang[k][0] = p->unk_80[1];
            w->ang[k][1] = p->unk_80[2];
            w->ang[k][2] = p->heading;
            p->move_speed = p->move_speed - 0.025f;
            if (p->move_speed <= 0.0f) {
                p->move_speed = 0.0f;
            }
        }
        side = w->side[k];
        if (w->frame == tbl[side + 2]) {
            w->flare_a[k] = flare_create(0.05f, w, w->matrix[k], (k & 0xff) << 7, tbl[side]);
            w->flare_b[k] = flare_create(0.05f, w, w->matrix[k], ((k & 0xff) << 7) | 1, tbl[side]);
        }
    }
}
