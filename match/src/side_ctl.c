/* side_ctl.c: the side controller (side_ctl.h): its make (the sides' colours by the players in play and their scores,
   the ships' flags), its place of a side on the stage (through the stage's view matrix), and its fire (a ring of
   bullets at a side's point, and a sound, on the frame the side's count reaches its fire). */
#include "sdk.h"
#include "task.h"
#include "bullet.h"
#include "sound.h"
#include "title.h"
#include "player.h"
#include "side_ctl.h"

extern void side_ctl_update(void *work);           /* 8C0CF994: the controller's update (side_ctl_update.c) */
extern void FUN_8c0cf5ac(void *work);           /* 8C0CF5AC: its draw */
extern Uint8 play_mode;                         /* 8C174E4C: the players in play (bits 0 and 1); 3 when the scores decide */
extern Uint8 player_dir_q[4];                   /* 8C1E7E84: each player's direction byte and its rising edges (2 * pl) */
extern Sint32 rand16(void);                     /* 8C079530 */
extern Player *ships_q[2];                      /* 8C1E7E88: the ships' work by player */
extern StageState stage_state_q;               /* 8C1E7D24 (title.h) */

/* the stage's view matrix, in stage_state_q (+0x144): x rotation, two y rotations, a z rotation (turned negative) and the
   translation (its three floats) */
typedef struct SideView {
    Sint32 rot_x;                   /* +0x144 */
    Sint32 rot_y1;                  /* +0x148 */
    Sint32 rot_y2;                  /* +0x14C */
    Sint32 rot_z;                   /* +0x150 */
    NJS_VECTOR trans;               /* +0x154 */
} SideView;

#define SIDE_VIEW (*(SideView *)((Uint8 *)&stage_state_q + 0x144))

/* 8C0D0204: makes the side controller's task (list 2, work 0x290, level 0x81) and sets it: frame 0, the sides' colours
   (when the scores decide, the lower side's ship is colour 1; else each side on is colour 0 and off is -1 by play_mode),
   its four angles by rand16, its rate 0.5. Then the two ships (ships_q) lose their flags 0x10/0x40 and get 0x02, 0x08
   and 0x20 and the direction bytes their bits 0x70 */
void side_ctl_make(void)
{
    SideCtl *w;

    w = task_create(side_ctl_update, FUN_8c0cf5ac, 0x290, 2);
    if (w != 0) {
        ((Task *)w - 1)->level = 0x81;
        w->unk_04 = 0xFF;
        w->state = 0;
        w->frame = 0;
        w->unk_152 = 0;
        w->unk_158 = 0.5f;
        w->unk_153 = 0;
        w->unk_164 = 0;
        w->angle[0] = rand16();
        w->angle[1] = rand16();
        w->angle[2] = rand16();
        w->angle[3] = rand16();
        w->fire[1] = 0;
        w->fire[0] = 0;
        if (play_mode == 3) {
            if (stage_state_q.score[0] < stage_state_q.score[1]) {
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
        w->unk_138 = 0;
        w->unk_13c = 0;
    }
    ships_q[0]->flags0 |= 2;
    player_dir_q[0] &= 0x8F;
    player_dir_q[1] &= 0x8F;
    ships_q[0]->flags0 |= 8;
    ships_q[0]->flags0 |= 0x20;
    ships_q[1]->flags0 |= 2;
    player_dir_q[2] &= 0x8F;
    player_dir_q[3] &= 0x8F;
    ships_q[1]->flags0 |= 8;
    ships_q[1]->flags0 |= 0x20;
}

/* 8C0CF790: a side's point on the stage: the stage's view (translate, then the rotations) set up, the side's place (x, 0,
   -y) turned through it into point[side], the matrix put back */
void side_ctl_place(SideCtl *w, Uint32 side)
{
    NJS_VECTOR v;

    side &= 0xFF;
    njPushMatrixEx();
    njTranslateEx(&SIDE_VIEW.trans);
    njRotateY(0, SIDE_VIEW.rot_y1);
    njRotateX(0, SIDE_VIEW.rot_x);
    njRotateZ(0, -SIDE_VIEW.rot_z);
    njRotateY(0, SIDE_VIEW.rot_y2);
    v.x = w->pos[side][0];
    v.y = 0.0f;
    v.z = -w->pos[side][1];
    njCalcPointEx(&v, (NJS_VECTOR *)w->point[side]);
    njPopMatrixEx();
}

/* 8C0CF868: a side's fire, when its frame is the side's fire frame (1 for colour 0, 0x1F for colour 1): a ring of 17 bullets
   at its point, then a ring of 9 a little slower, with a sound; one frame after it, the side's fire flag is set. Nothing
   for a side that is off */
void side_ctl_fire(SideCtl *w, Uint32 side)
{
    NJS_VECTOR vel;
    Sint16 want;
    Sint32 spin;

    side &= 0xFF;
    if (w->side[side] >= 0) {
        want = w->side[side] == 0 ? 1 : 0x1F;
        if (w->frame == want) {
            vel.x = 0.0f;
            vel.y = 4.0f;
            vel.z = 0.0f;
            bullet_ring(0x92, (NJS_POINT3 *)w->point[side], (NJS_POINT3 *)&vel, 17, 0.0f, 1.0f, 0.5f, 1.75f, 0.995f);
            bullet_ring(0x92, (NJS_POINT3 *)w->point[side], (NJS_POINT3 *)&vel, 9, 0.0f, 0.75f, 0.5f, 1.75f, 0.995f);
            {
                Sint32 angle = rand16();
                spin = (rand16() & 0x1FF) - 0x100;
                bullet_create(0x10, (NJS_POINT3 *)w->point[side], (NJS_POINT3 *)&vel, angle, spin, 0.0f, 1.0f, 7.5f);
            }
            snd_midi_play(0, 0x102);
        } else if (w->frame == want + 1) {
            w->fire[side] = 1;
        }
    }
}
