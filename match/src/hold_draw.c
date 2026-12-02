/* hold_draw.c: the draw of the holding thing's two sides in the second holding task (hold_draw.h): a side's ship and
   its two glows, and the task's draw of both sides. */
#include "sdk.h"
#include "sprite.h"
#include "player.h"
#include "player_update.h"
#include "script.h"
#include "hold_draw.h"

extern Float rand_f(void);                              /* 8C07954C: -1 to 1 */

/* 8C0CF2C4: side k's glow j: when its byte +0x152 is not 0, a sprite (0x10A02) at the glow's size: 1.001 deep, the
   colour of the ship's mode (0x10 set: 0x840000, else 0x870000), its size the work's +0x158 with a random 1/8 more; the
   byte is the alpha (draw_color_a's byte 3); when +0x164 is not 0, a second sprite (0x10900) at 5 times it, turned by the
   glow's angle (+0x168 by side and glow) */
void hold_glow(Uint32 k, Uint32 j, HoldWork *w)
{
    Uint32 flags;
    Float scale[2];
    Float r;

    if (w->unk_152[0] != 0) {
        if ((ships_q[k & 0xFF]->mode & 0x10) == 0) {
            flags = 0x870000;
        } else {
            flags = 0x840000;
        }
        r = rand_f();
        scale[0] = HOLD_F(w, 0x158) * (r * 0.125f + 1.0f);
        ((Uint8 *)&draw_color_a)[3] = w->unk_152[0];
        scale[1] = scale[0];
        sprite_draw_here_z(1.001f, flags | 0x21000000, 0x10A02, (NJS_POINT2 *)scale, 0);
        if (HOLD_F(w, 0x164) != 0.0f) {
            scale[0] = HOLD_F(w, 0x164) * 1.25f * 4.0f;
            scale[1] = scale[0];
            sprite_draw_here_z(1.001f, flags | 0x21000000, 0x10900, (NJS_POINT2 *)scale,
                               *(Sint32 *)((Uint8 *)w + 0x168 + (k & 0xFF) * 8 + (j & 0xFF) * 4));
        }
    }
}

/* 8C0CF3E4: side k's ship and glows, when the side is held (its byte +1 not -1) and its byte +0x154 is 0: the stage's
   view (the path's place and angles, and the ship's roll), the ship's model when it is in its first three states and
   not hidden, then the two glows, each at its place in the side's matrix (+0x178 and +0x1B8 by side) */
void hold_side_draw(Sint32 k, HoldWork *w)
{
    Player *s;
    Uint8 *m;

    if (w->side[k] >= 0 && ((Uint8 *)w)[0x154 + k] == 0) {
        njPushMatrixEx();
        njTranslateEx(&stage_state_q.path_pos);
        njRotateY(0, stage_state_q.path_ang[1]);
        njRotateX(0, stage_state_q.path_ang[0]);
        njRotateZ(0, -stage_state_q.path_extra);
        njRotateY(0, stage_state_q.path_ang[2]);
        njTranslate(0, w->pos[k].x, w->pos[k].z, -w->pos[k].y);
        njRotateZ(0, w->rot[k][2]);
        s = ships_q[k];
        if (s->state <= 2 && (s->flags0 & 4) != 0) {
            player_model_draw(s);
        }
        m = (Uint8 *)w + k * 0x80;
        njPushMatrixEx();
        njTranslate(0, 1.75f, 2.5f, 0.5f);
        njRotateY(0, 0x8000);
        njGetMatrix((Float (*)[16])(m + 0x178));
        hold_glow(k, 0, w);
        njPopMatrixEx();
        njPushMatrixEx();
        njTranslate(0, -1.75f, 2.5f, 0.5f);
        njRotateY(0, 0x8000);
        njGetMatrix((Float (*)[16])(m + 0x1B8));
        hold_glow(k, 1, w);
        njPopMatrixEx();
        njPopMatrixEx();
    }
}

/* 8C0CF5AC: the task's draw: side 0, then side 1 */
void hold_sides_draw(void *work)
{
    hold_side_draw(0, work);
    hold_side_draw(1, work);
}
