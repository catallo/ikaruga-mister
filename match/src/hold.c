/* hold.c: the holding thing's two parts together: each part's set-up (hold_part_setup), its draw (hold_part_draw, with the
   ship it holds), its step (hold_part_step), and the two parts' draw and step (hold_draw, hold_arrived). */
#include "sdk.h"
#include "aim.h"
#include "player.h"
#include "player_update.h"
#include "script.h"
#include "hold_side.h"
#include "hold.h"

/* 8C11472C: the set-up's goal places by colour (6 floats: colour 0, then colour 1) */
Float hold_setup_tab[6] = { 4.5f, -7.5f, 22.5f, 15.0f, 10.0f, 0.0f };

/* 8C114744: the set-up's goal angles by colour */
Sint32 hold_setup_rot_tab[6] = { 0x2380, 0x600, -0xCA00, 0x2A00, 0xE00, 0x10800 };

/* 8C0CD2CC: part k's draw, when the part is on: its matrix at its place and angles (the stage path's view when the camera
   is 0, the flat view when it is 1, else none), kept in the work; the ship's model is drawn when it is in view (state below 3)
   and its flag 4 is set */
void hold_part_draw(Uint32 k, HoldWork *w)
{
    Player *s;

    if (w->side[k] >= 0) {
        njPushMatrixEx();
        if (DAT_8c1e7e90->on == 0) {
            njTranslateEx(&stage_state_q.path_pos);
            njRotateY(0, stage_state_q.path_ang[1]);
            njRotateX(0, stage_state_q.path_ang[0]);
            njRotateZ(0, -stage_state_q.path_extra);
            njRotateY(0, stage_state_q.path_ang[2]);
            njTranslate(0, w->pos[k].x, w->pos[k].z, -w->pos[k].y);
            njRotateX(0, w->rot[k][0] - 0x4000);
            njRotateY(0, w->rot[k][1]);
            njRotateZ(0, w->rot[k][2]);
        } else if (DAT_8c1e7e90->on == 1) {
            njTranslate(0, w->pos[k].x, w->pos[k].y, w->pos[k].z - (Float)DAT_8c1e7e90->dist);
            njRotateX(0, w->rot[k][0]);
            njRotateY(0, w->rot[k][1]);
            njRotateZ(0, w->rot[k][2]);
        }
        njGetMatrix((NJS_MATRIX *)w->matrix[k]);
        s = ships_q[k];
        if (((Uint8 *)s)[3] < 3 && (s->flags0 & 4) != 0) {
            player_model_draw(s);
        }
        njPopMatrixEx();
    }
}

/* 8C0CD488: the draw of both parts (0 and 1) */
void hold_draw(void *work)
{
    hold_part_draw(0, work);
    hold_part_draw(1, work);
}

/* 8C0CD4A8: part k's step, when the part is on: below progress 0x8000 its place and angles are the aim_lerp of its start and
   goal (the angles as floats, back to ints), at 0x8000 and above they are the goal's */
void hold_part_step(Uint8 k, HoldWork *w)
{
    Float ia[3], ib[3], ang[3];

    if (w->side[k] >= 0) {
        if (w->progress < 0x8000) {
            ia[0] = (Float)w->start_rot[k][0];
            ia[1] = (Float)w->start_rot[k][1];
            ia[2] = (Float)w->start_rot[k][2];
            ib[0] = (Float)w->goal_rot[k][0];
            ib[1] = (Float)w->goal_rot[k][1];
            ib[2] = (Float)w->goal_rot[k][2];
            aim_lerp((Float *)&w->pos[k], (Float *)&w->start[k], (Float *)&w->goal[k], w->progress);
            aim_lerp(ang, ia, ib, w->progress);
            w->rot[k][0] = (Sint32)ang[0];
            w->rot[k][1] = (Sint32)ang[1];
            w->rot[k][2] = (Sint32)ang[2];
        } else {
            w->pos[k].x = w->goal[k].x;
            w->pos[k].y = w->goal[k].y;
            w->pos[k].z = w->goal[k].z;
            w->rot[k][0] = w->goal_rot[k][0];
            w->rot[k][1] = w->goal_rot[k][1];
            w->rot[k][2] = w->goal_rot[k][2];
        }
    }
}

/* 8C0CD628: the step of both parts; 1 when the work's progress (+0x98) is past 0x7FFF, which is when they have arrived */
Sint32 hold_arrived(void *work)
{
    hold_part_step(0, work);
    hold_part_step(1, work);
    return *(Sint32 *)((Uint8 *)work + 0x98) > 0x7FFF;
}

/* 8C0CD7DC: part k's set-up. When the part is on, its two flares are made at its matrix (flare_create, glow 0.0, hold 30
   when on is 0, else 0; flags k << 7 and that | 1); its place is the ship's, its start the same; its angles are the ship's
   (x plus 0x4000), its start the same; its goal place and angles come from the tables by on. The ship's flags0 bit 4 is set
   in any case */
void hold_part_setup(Uint8 k, HoldWork *w)
{
    Player *p = ships_q[k];
    Float tab_pos[6];
    Sint32 tab_rot[6];
    Sint32 st;
    Uint16 hold;

    tab_pos[0] = hold_setup_tab[0];
    tab_pos[1] = hold_setup_tab[1];
    tab_pos[2] = hold_setup_tab[2];
    tab_pos[3] = hold_setup_tab[3];
    tab_pos[4] = hold_setup_tab[4];
    tab_pos[5] = hold_setup_tab[5];
    tab_rot[0] = hold_setup_rot_tab[0];
    tab_rot[1] = hold_setup_rot_tab[1];
    tab_rot[2] = hold_setup_rot_tab[2];
    tab_rot[3] = hold_setup_rot_tab[3];
    tab_rot[4] = hold_setup_rot_tab[4];
    tab_rot[5] = hold_setup_rot_tab[5];

    if (w->side[k] >= 0) {
        st = w->side[k];
        hold = st == 0 ? 0x1E : 0;
        w->flare_a[k] = flare_create(0.0f, w, w->matrix[k], k << 7, hold);
        w->flare_b[k] = flare_create(0.0f, w, w->matrix[k], (k << 7) | 1, hold);
        w->pos[k].x = p->pos[0];
        w->pos[k].y = p->pos[1];
        w->pos[k].z = p->pos[2];
        w->start[k].x = w->pos[k].x;
        w->start[k].y = w->pos[k].y;
        w->start[k].z = w->pos[k].z;
        w->rot[k][0] = p->unk_80[1] + 0x4000;
        w->rot[k][1] = p->unk_80[2];
        w->rot[k][2] = p->heading;
        w->start_rot[k][0] = w->rot[k][0];
        w->start_rot[k][1] = w->rot[k][1];
        w->start_rot[k][2] = w->rot[k][2];
        w->goal[k].x = tab_pos[st * 3];
        w->goal[k].y = tab_pos[st * 3 + 1];
        w->goal[k].z = tab_pos[st * 3 + 2];
        w->goal_rot[k][0] = tab_rot[st * 3];
        w->goal_rot[k][1] = tab_rot[st * 3 + 1];
        w->goal_rot[k][2] = tab_rot[st * 3 + 2];
    }
    p->flags0 = p->flags0 | 4;
}
