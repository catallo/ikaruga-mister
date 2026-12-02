/* wing_alt.c: the other kind of wing (wing_alt.h): its draw, its place by the progress, and its two waves. The draw
   puts each wing's model on the path (mode 0 of the camera: the path's transform, the wing's place with y and z
   exchanged) or at its place less the camera's distance (mode 1); the ship's model is drawn with it when the ship is
   in the game and not hidden. */
#include "sdk.h"
#include "aim.h"
#include "player_update.h"
#include "wave_fx.h"
#include "wing_alt.h"

/* 8C0B6070: wing i's model when the wing is on: the matrix from its place and angles, the ship's model with it when
   the ship is in (state 2 or less) and not hidden; the matrix is kept in the work */
void wing_alt_draw_one(Sint32 i, WingAlt *w)
{
    Player *p;

    if (w->side[i] >= 0) {
        njPushMatrixEx();
        if (DAT_8c1e7e90->on == 0) {
            njTranslateEx(&stage_state_q.path_pos);
            njRotateY(0, stage_state_q.path_ang[1]);
            njRotateX(0, stage_state_q.path_ang[0]);
            njRotateZ(0, -stage_state_q.path_extra);
            njRotateY(0, stage_state_q.path_ang[2]);
            njTranslate(0, w->pos[i].x, w->pos[i].z, -w->pos[i].y);
            njRotateX(0, w->rot[i][0] - 0x4000);
            njRotateY(0, w->rot[i][1]);
            njRotateZ(0, w->rot[i][2]);
        } else if (DAT_8c1e7e90->on == 1) {
            njTranslate(0, w->pos[i].x, w->pos[i].y, w->pos[i].z - (Float)DAT_8c1e7e90->dist);
            njRotateX(0, w->rot[i][0]);
            njRotateY(0, w->rot[i][1]);
            njRotateZ(0, w->rot[i][2]);
        }
        njGetMatrix(&w->matrix[i]);
        p = ships_q[i];
        if (p->state < 3 && (p->flags0 & 4) != 0) {
            player_model_draw(p);
        }
        njPopMatrixEx();
    }
}

/* 8C0B622C: the task's draw: both wings */
void wing_alt_draw(WingAlt *w)
{
    wing_alt_draw_one(0, w);
    wing_alt_draw_one(1, w);
}

/* 8C0B624C: wing i's place and angles: while the progress is under 0x8000 the place and the angles are blended from
   the start to the goal (aim_lerp, the progress as the angle); at 0x8000 and on they are the goal's */
void wing_alt_place(Uint32 i, WingAlt *w)
{
    Float ra[3], rb[3], ro[3];
    Sint32 k;

    i = i & 0xFF;
    if (w->side[i] >= 0) {
        if (w->progress < 0x8000) {
            for (k = 0; k < 3; k++) {
                ra[k] = (Float)w->start_rot[i][k];
                rb[k] = (Float)w->goal_rot[i][k];
            }
            aim_lerp((Float *)&w->pos[i], (Float *)&w->start[i], (Float *)&w->goal[i], w->progress);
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

/* 8C0B63CC: both wings' places; 1 when the progress is past 0x7FFF */
Sint32 wing_alt_place_all(WingAlt *w)
{
    wing_alt_place(0, w);
    wing_alt_place(1, w);
    return w->progress > 0x7FFF;
}

/* 8C0B63FC: a charge wave at a place and angles (31 segments, scale 0.5, its radius shrinks, alpha full from the
   start); the colour is in the sprite. Returns the wave */
Wave *wing_alt_wave_a(Uint32 colour, Float *pos, Sint32 *rot)
{
    Float scale[2];
    Float factor[2];
    WaveSpec spec;

    scale[0] = 0.5f;
    scale[1] = 0.5f;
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
    spec.sprite = (colour & 0xFF) << 16 | 0x1800000;
    spec.flags = 7;
    spec.step = 10;
    spec.alpha = 0;
    spec.duration = 0;
    return wave_create(&spec, 0x1F);
}

/* 8C0B64B4: a burst wave at a place and angles (31 segments, growing, alpha steps down from frame 50). Returns it */
Wave *wing_alt_wave_b(Uint32 colour, Float *pos, Sint32 *rot)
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
    spec.sprite = (colour & 0xFF) << 16 | 0x1800000;
    spec.flags = 5;
    spec.step = 0xfff8;
    spec.alpha = 0xff;
    spec.duration = 0x32;
    return wave_create(&spec, 0x1F);
}
