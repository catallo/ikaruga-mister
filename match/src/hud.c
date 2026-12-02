/* hud.c: a player's HUD: the name and score (or the total of both) at one side of the screen, the lives, the power
   gauge (twelve cells, each of ten) and the chain counter that slides in when a chain is made. One task a
   player on list 5: hud_create makes it, hud_update runs the gauge and the chain, hud_draw draws them. */
#include <stdio.h>
#include "sdk.h"
#include "task.h"
#include "script.h"
#include "score.h"
#include "sprite.h"
#include "sprite2d.h"
#include "text.h"
#include "attract.h"
#include "game.h"
#include "player_update.h"
#include "hud.h"

extern Float DAT_8c0e0128[];    /* a gauge cell's corners as (down, across) pairs: (4,0) (16,0) (12,12) (0,12) */
extern Float DAT_8c0e0148[];    /* where the name and score go: (632,16) player 1, (632,288) player 2 */
extern Float DAT_8c0e0164[];    /* where the lives go: (20,16), (20,464) */
extern Float DAT_8c0e017c[];    /* where the chain counter's mark goes: (100,-40), (468,-40) */
extern char *DAT_8c0e0174[];    /* the names "1P" and "2P" */
extern SpritePos DAT_8c0e0158;   /* where TOTAL goes: (632,240) */
extern Sint8 DAT_8c200dec;      /* the chain counter slides while it is not negative (not named) */

/* 8C085B90: draws a player's HUD. A player who is out of the game shows the credit message instead. Else: the
   name and score (or, for a while, the total of both), the lives, the gauge and the chain counter */
void hud_draw(void *work)
{
    Hud *w = work;
    char lives[16];
    char name[16];
    char total[36];
    SpritePos p;
    SpritePos q;
    Uint8 i;

    if (ships_q[w->player]->state == 4) {
        if (stage_state_q.unk_18 == 0 || stage_state_q.flags[2] != 0 || stage_state_q.flags[1] != 0) {
            credit_msg_draw(w->player);
        } else if ((Uint8)g_frame >= 0x80) {
            credit_msg_draw(w->player);
        }
        return;
    }
    if (stage_state_q.unk_18 != 0 && (Uint8)g_frame < 0x80) {
        if (w->player == 0 || (w->player == 1 && (DAT_8c174e4c & 1) == 0)) {
            sprintf(total, "TOTAL %8d", score_units_add(score_total[0], score_total[1]));
            text_draw(0x4000100, total, &DAT_8c0e0158, 0);
        }
    } else {
        sprintf(name, "%s %8d", DAT_8c0e0174[w->player], score_total[w->player]);
        text_draw(0x4000000, name, (SpritePos *)&w->name_x, 0);
    }
    if (DAT_8c174e40 != 0 && g_mode_prev == 6) {
        sprintf(lives, "{*-");
    } else {
        sprintf(lives, "{*%d", stage_state_q.unk_02[w->player]);
    }
    text_draw(w->player == 0 ? 0x4000000 : 0x4000200, lives, (SpritePos *)&w->lives_x, 0);
    if (stage_state_q.flags[7] == 0) {
        draw_blend(0);
        njDrawLineExStart(0.5f, ships_q[w->player]->side == 0 ? 0xC0E0FFFF : 0xC0FFFFE0, 1);
        for (i = 0; i < 12; i++) {
            njDrawLine2DExSetStrip((NJS_POINT2 *)w->line[i], 1.0019f, 5);
        }
        njDrawLineExEnd();
        if (w->cells != 0) {
            draw_blend(0);
            njDrawPolygon2DExStart(1);
            for (i = 0; i < w->cells; i++) {
                njDrawPolygon2DExSetData((NJS_POLYGON_VTX *)w->cell[i], 4);
            }
            njDrawPolygon2DExEnd();
        }
    }
    if (w->chain_on != 0) {
        p.y = DAT_8c0e017c[w->player * 2 + 1];
        p.x = DAT_8c0e017c[w->player * 2] + (w->player == 0 ? -w->slide : w->slide);
        p.z = 1.0016f;
        sprite_draw_pos(0x400000C, 0x11401, &p, 0);
        sprite_draw_pos(0x400000C, 0x11402, &p, 0);
        p.x += 8.0f;
        p.y += 4.0f;
        for (i = 0; i < w->chain_n; i++) {
            sprite_draw_pos(0x400000C, w->chain_dark == 0 ? 0x11500 : 0x11400, &p, 0);
            if (w->chain_time >= 0 && (w->chain_n > 2 || w->chain_n - 1 == i)) {
                Uint8 m = w->chain_n == 3 ? 2 : 4;

                if (((Sint8)w->chain_time & m) == 0) {
                    q.x = p.x + 8.0f;
                    q.y = p.y + 8.0f;
                    q.z = 1.0017f;
                    q.sx = (Float)(w->chain_time & (m - 1)) * 0.1f + 0.4f;
                    q.sy = q.sx;
                    ((Uint8 *)&draw_color_a)[3] = 0xFF - ((m - 1) - (w->chain_time & (m - 1))) * (100 / m);
                    sprite_draw_pos((w->chain_dark == 0 ? 0x870000 : 0x840000) | 0x2100000E, 0x10A00, &q, 0);
                }
            }
            p.x += 20.0f;
        }
    }
}

/* 8C08654C: makes a player's HUD (task 8C0860BC/8C085B90, work 0x50C, list 5): its places, the cells' corners and
   outlines (twelve, 16 apart down the side, the player 1's from 16, the player 2's from 272) */
void hud_create(Uint8 player)
{
    Hud *w;
    Float y;
    Uint16 i;
    Uint16 j;

    w = task_create(hud_update, hud_draw, sizeof(Hud), 5);
    if (w == 0) {
        return;
    }
    w->player = player;
    w->blink = 0;
    ((Task *)w)[-1].level = 200;
    w->name_x = DAT_8c0e0148[w->player * 2];
    w->name_y = DAT_8c0e0148[w->player * 2 + 1];
    w->name_z = 1.0019f;
    w->lives_x = DAT_8c0e0164[w->player * 2];
    w->lives_y = DAT_8c0e0164[w->player * 2 + 1];
    w->lives_z = 1.0019f;
    y = w->player == 0 ? 16.0f : 272.0f;
    for (i = 0; i < 12; i++) {
        for (j = 0; j < 4; j++) {
            w->line[i][j][0] = 36.0f - DAT_8c0e0128[j * 2 + 1];
            w->line[i][j][1] = y + DAT_8c0e0128[j * 2];
        }
        w->line[i][4][0] = w->line[i][0][0];
        w->line[i][4][1] = w->line[i][0][1];
        y += 16.0f;
        w->cell[i][3].z = 1.0019f;
        w->cell[i][2].z = 1.0019f;
        w->cell[i][1].z = 1.0019f;
        w->cell[i][0].z = 1.0019f;
    }
    w->power = 0xFF;
    w->chain_on = 1;
    w->chain_seen = 0xFF;
    w->chain_time = 0xFF;
    w->slide = 0.0f;
    w->slide_speed = 0.0f;
}

/* 8C0860BC: the HUD's update. When the player's power changes, the cells' corners are laid out again (a cell's
   tenth: full cells are 10 wide, the last as many as the power leaves). The cells' colours are set each frame
   (the part-filled one pulses with the blink). The chain counter follows the player's chain: a change of kills
   starts its flash (a count of 4, or 62 at 3 kills, which then clears the kills); and the counter slides out
   while it is shown (a speed of 0.25 up to 1.5), ending at 100 */
void hud_update(void *work)
{
    Hud *w = work;
    Uint32 pl;
    Uint8 power;
    Uint8 i;
    Uint8 chain;
    Uint8 kills;
    Uint8 dark;

    pl = w->player;
    power = stage_state_q.power[pl];
    if (w->power != power) {
        Float fx, fy;
        Float n;
        Uint8 rem;
        Uint8 k;
        Uint8 len;
        HudVtx *c;

        if (pl == 0) {
            fx = 36.0f;
            fy = 16.0f;
        } else {
            fx = 36.0f;
            fy = 448.0f;
        }
        w->power = power;
        w->cells = stage_state_q.power[pl] / 10;
        w->full = w->cells;
        if (stage_state_q.power[pl] % 10 != 0) {
            w->cells++;
        }
        rem = power;
        for (k = 0; k < w->cells; k++) {
            len = 10;
            if (rem < 10) {
                len = rem % 10;
            }
            n = (Float)len;
            c = w->cell[k];
            if (w->player == 0) {
                c[0].x = (fx - DAT_8c0e0128[1]) - 1.0f;
                c[0].y = fy + DAT_8c0e0128[0];
                c[1].x = fx - DAT_8c0e0128[7];
                c[1].y = fy + DAT_8c0e0128[6];
                c[2].x = c[0].x;
                c[2].y = c[0].y + n + 1.0f;
                c[3].x = c[1].x;
                c[3].y = c[1].y + n + 1.0f;
                fy += 16.0f;
            } else {
                c[0].x = (fx - DAT_8c0e0128[1]) - 1.0f;
                c[0].y = fy + DAT_8c0e0128[0] + (10.0f - n);
                c[1].x = fx - DAT_8c0e0128[7];
                c[1].y = fy + DAT_8c0e0128[6] + (10.0f - n);
                c[2].x = c[0].x;
                c[2].y = fy + DAT_8c0e0128[0] + 11.0f;
                c[3].x = c[1].x;
                c[3].y = fy + DAT_8c0e0128[6] + 11.0f;
                fy -= 16.0f;
            }
            rem -= 10;
        }
    }
    w->blink++;
    w->blink &= 0x7F;
    for (i = 0; i < w->cells; i++) {
        Uint32 a, b;

        if (i < w->full) {
            if (ships_q[w->player]->side == 0) {
                a = (g_frame_run & 2) ? 0xFFC0FFFF : 0xC0007FFF;
                b = (g_frame_run & 2) ? 0xFF407FFF : 0xC00000FF;
            } else {
                a = (g_frame_run & 2) ? 0xFFFFFFC0 : 0xC0FF7F00;
                b = (g_frame_run & 2) ? 0xFFFF7F40 : 0xC0FF0000;
            }
        } else {
            Uint8 t = w->blink;
            Uint8 u;

            if (t > 0x3F) {
                t = 0x80 - t;
            }
            u = 0x5F - t;
            t = t + 0x1F;
            if (ships_q[w->player]->side == 0) {
                a = (t * 2 + (t >> 1)) * 0x100 | 0xA00000FF;
                b = (u * 2 + (u >> 1)) * 0x100 | 0xA00000FF;
            } else {
                a = (t * 2 + (t >> 1)) * 0x100 | 0xA0FF0000;
                b = (u * 2 + (u >> 1)) * 0x100 | 0xA0FF0000;
            }
        }
        w->cell[i][0].col = a;
        w->cell[i][1].col = a;
        w->cell[i][2].col = b;
        w->cell[i][3].col = b;
    }
    chain = stage_state_q.chain[w->player];
    kills = chain & 15;
    dark = ((chain >> 4) & 1) == 0;
    if (w->chain_seen != kills || w->chain_dark != dark) {
        w->chain_n = kills;
        w->chain_dark = dark;
        if (w->chain_n == 3) {
            w->chain_time = 0x3E;
        } else {
            w->chain_time = 4;
        }
        w->chain_seen = w->chain_n;
    }
    if (w->chain_time >= 0) {
        w->chain_time--;
        if (w->chain_time < 0 && w->chain_n == 3) {
            w->chain_n = 0;
        }
    }
    if (w->chain_on != 0 && DAT_8c200dec >= 0) {
        if (w->slide_speed < 1.5f) {
            w->slide_speed += 0.25f;
        }
        w->slide += w->slide_speed;
        if (w->slide > 100.0f) {
            w->chain_on = 0;
        }
    }
}
