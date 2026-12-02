/* player_shot.c: the draw of the player's shot (task on list 2, work 0x64, made by shot_create_q): while it flies, its
   sprite and its object's draw; when it has hit, the hit effects (hit_fx_create) and the end. */
#include "sdk.h"
#include "ikmath.h"
#include "game.h"
#include "sprite.h"
#include "task.h"
#include "script.h"
#include "player_update.h"

void FUN_8c08a5e4();                                    /* 8C08A5E4: an object's draw (n, the object) */
void FUN_8c08a84c();                                    /* 8C08A84C: a place's effect (n, the place) */
void FUN_8c08a394();                                    /* 8C08A394: an object's set-up (the object, ... the table, 0) */
extern Uint8 DAT_8c0e0400[];                            /* the object's table (8C0E0400) */
extern Uint8 DAT_8c0e0408[];                            /* the shot's sprite scales: 8 bytes a kind (8C0E0408 + 8 * kind) */

/* 8C088664: the shot's draw. Not hit (+0x27 0): while it is not yet at the end of its flight (+3 or +4 set), its
   sprite at its place (the camera's depth off z) and its object's draw; else its hit effect and the end. Hit: its
   hit effects (kind from +0x27's bits), its object's last draw when it is the first of the two, and the end */
void shot_draw_q(ShotWork *w)
{
    Uint32 uVar2;

    if (w->hit == 0) {
        if (w->visible == 0 || w->unk_04[0] != 0) {
            njPushMatrixEx();
            njTranslate(0, w->pos[0], w->pos[1], w->pos[2] - (Float)DAT_8c1e7e90->dist);
            sprite_draw_here_z(1.0f, (w->side & 1) == 0 ? 0x810000 : 0,
                               ((w->kind >> 1) & 3) + 0x10D00,
                               (NJS_POINT2 *)(DAT_8c0e0408 + 8 * w->pl), 0);
            if (w->pl == 0 && w->kind == 1)
                njTranslate(0, 0.0f, -1.0f, 0.0f);
            FUN_8c08a5e4(2, &w->sub_flags);
            njPopMatrixEx();
        } else {
            FUN_8c08a84c(1, w->pos);
            hit_fx_create(w->side, w->pos, 0, 0);
            task_end(w);
        }
    } else {
        uVar2 = 0;
        if ((w->hit & 0x80) != 0)
            uVar2 = ((w->hit >> 4) & 3) == (w->side & 3) ? 2 : 3;
        hit_fx_create(w->side, w->pos, uVar2 >> 1, uVar2 & 1);
        if (w->pl == 0 && w->unk_28 < 1) {
            FUN_8c08a394(&w->sub_flags, w->side, 1, 2, DAT_8c0e0400, 0);
            w->sub_flags = w->sub_flags | 0x51;
            w->pos[1] = w->pos[1] - w->speed;
            if (w->kind == 2)
                w->pos[1] = w->pos[1] - 1.0f;
            njPushMatrixEx();
            njTranslate(0, w->pos[0], w->pos[1], w->pos[2] - (Float)DAT_8c1e7e90->dist);
            FUN_8c08a5e4(2, &w->sub_flags);
            njPopMatrixEx();
        }
        task_end(w);
    }
}
