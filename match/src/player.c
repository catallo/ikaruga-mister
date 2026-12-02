/* player.c: the player's ship: its draw (the stage path's view or the flat one, the model with its glow and parts,
   the shadow and the marker), the pad to the direction byte (player_input_q), the ship's side and its effect at
   the start. The ship's work is Player (player.h). */
#include <stdio.h>
#include "sdk.h"
#include "task.h"
#include "sprite.h"
#include "model.h"
#include "light.h"
#include "ikmath.h"
#include "game.h"
#include "main.h"
#include "script.h"
#include "player.h"

void FUN_8c08a5e4(Sint32 n, void *part);        /* 8C08A5E4: a ship part's draw (0: the part at +0x9C, 1: at +0xF4) */
void FUN_8c08caa0(void *block, Sint32 n);       /* 8C08CAA0: an effect's emitter; its block is made on the stack */
extern Uint8 player_dir_q[4];                   /* 8C1E7E84: each player's direction byte, then its rising edges */
extern Uint32 DAT_8c0e029c[];                   /* 8C0E029C: the pad masks by index (CONFIG's keys are indexes) */
extern Float DAT_8c0e0290[3];                   /* 8C0E0290: the glow's colour */
Float rand_f(void);                             /* 8C07954C: a random number from -1 to 1 */

/* CONFIG's keys by player, in stage_state_q's unk_0e: B1 at +0x0E, B2 at +0x10, the bomb at +0x12 */
#define KEY_B1(pl)      (((Uint8 *)&stage_state_q)[0x0E + (pl)])
#define KEY_B2(pl)      (((Uint8 *)&stage_state_q)[0x10 + (pl)])
#define KEY_BOMB(pl)    (((Uint8 *)&stage_state_q)[0x12 + (pl)])
/* the ships: script.h's DAT_8c1e7e88 (StageShip *), read as Player */
#define SHIP(pl)        ((Player *)DAT_8c1e7e88[(pl)])
/* 1 << pl, as the game computes it for a player number below 0 too */
#define PL_BIT(pl)      ((Sint32)(pl) < 0 ? 1 >> (~(Sint32)(pl) & 0x1F) + 1 : 1 << ((Sint32)(pl) & 0x1F))

/* the spawn block of player_effect_create (on the stack, 0x50 bytes), as the game builds it */
typedef struct SpawnBlock {
    Float col[4];                   /* +0x00: 1, 1, 1, 1 */
    NJS_POINT3 *pos;                /* +0x10: the ship's place (the emitter's origin) */
    Sint32 *zero;                   /* +0x14: points at z44 */
    Float *c2;                      /* +0x18: points at col[2] */
    Float *c0;                      /* +0x1C: points at col[0] */
    Float f20, f24, f28, f2c, f30, f34; /* +0x20: 0, 1.28, 8, 1.2, 1, 0 */
    Sint32 flags;                   /* +0x38: 0x1800000 | (side 0: 7, else 4) << 16 */
    Uint8 b3c;                      /* +0x3C: 0 */
    Uint8 pad3d;
    Sint16 s3e;                     /* +0x3E: -7 */
    Uint8 b40;                      /* +0x40: 0xFF */
    Uint8 pad41;
    Sint16 s42;                     /* +0x42: 0 */
    Sint32 z44, z48, z4c;           /* +0x44: 0 */
} SpawnBlock;

/* 8C086F60: the ship's task draw. A ship in state 4 (out of the game) is brought in when DAT_8c174e4c has its player:
   to state 2 at the stage's first moment, else 0 or 5 (while a continue or the game over holds the player); 5 goes
   back to 0 when the hold is off. The ship is drawn unless flags0 or flags1 has 4, by the camera's kind (0: the
   stage path's view, 1: the flat view) */
void player_draw_q(Player *p)
{
    Uint32 bit;

    if (p->state == 4) {
        bit = PL_BIT(p->pl);
        if ((DAT_8c174e4c & bit) != 0) {
            stage_state_q.flags[1] &= ~bit;
            if (g_mode_prev == 6 && stage_state_q.section == 0 && stage_state_q.waits == 1) {
                p->state = 2;
            } else {
                bit = PL_BIT(p->pl);
                if (((DAT_8c174e54 | DAT_8c174e50) & bit) == 0) p->state = 0;
                else p->state = 5;
            }
        }
    } else if (p->state == 5) {
        bit = PL_BIT(p->pl);
        if (((DAT_8c174e54 | DAT_8c174e50) & bit) == 0) p->state = 0;
    }
    if (((p->flags1 | p->flags0) & 4) == 0) {
        if (DAT_8c1e7e90->on == 0) {
            player_draw_path(p);
        } else if (DAT_8c1e7e90->on == 1) {
            player_draw_flat(p);
        }
    }
}

/* 8C086D40: the ship in the stage path's view: the path's place and its angles, the ship's place (x, z, -y: the
   game's order and sign), its roll, its model */
void player_draw_path(Player *p)
{
    njPushMatrixEx();
    njTranslateEx((NJS_VECTOR *)&stage_state_q.path_pos);
    njRotateY(0, stage_state_q.path_ang[1]);
    njRotateX(0, stage_state_q.path_ang[0]);
    njRotateZ(0, -stage_state_q.path_extra);
    njRotateY(0, stage_state_q.path_ang[2]);
    njTranslate(0, p->pos[0], p->pos[2], -p->pos[1]);
    njRotateZ(0, p->rot_z);
    player_model_draw(p);
    njPopMatrixEx();
}

/* 8C086ECC: the ship in the flat view: its place (z less the camera's distance), the shadow, the marker while it
   is on, the model stood up at its heading */
void player_draw_flat(Player *p)
{
    njPushMatrixEx();
    njTranslate(0, p->pos[0], p->pos[1], p->pos[2] - (Float)DAT_8c1e7e90->dist);
    player_shadow_draw(p);
    if (p->blink != 0) player_marker_draw(p);
    njRotateX(0, 0x4000);
    njRotateZ(0, p->heading);
    player_model_draw(p);
    njPopMatrixEx();
}

/* 8C086B5C: the ship's model: with the marker's bit 0 the constant material's alpha is 0.25 and the flags take
   0x20000001; a glow of 1 or 2 is a point light at the ship (above and in front of it, 8 to 16 away); the model's
   motion; then its two parts (+0x9C unless flags0 or flags1 has 8, +0xF4 unless 0x20 or with unk_10) */
void player_model_draw(Player *p)
{
    Uint32 flags = 1;
    NJS_POINT3 at;

    if ((p->blink & 1) != 0) {
        flags = 0x20000001;
        draw_material_a.a = 0.25f;
    }
    if (p->counter != 0 && p->counter < 3) {
        translation_rot(&at);
        at.y += 4.0f;
        at.z += 4.0f;
        light_point(((flags & 3) >> 1) + 1, &at, DAT_8c0e0290, 8.0f, 16.0f);
        flags |= 0x4000;
    }
    flags |= p->side != 0 ? 0x10000 : 0;
    model_draw_motion(p->frame, flags, p->model, p->motion);
    if (((p->flags0 | p->flags1) & 8) == 0) FUN_8c08a5e4(0, p->part_a);
    if (((p->flags0 | p->flags1) & 0x20) == 0 || p->timer != 0) FUN_8c08a5e4(1, p->part_b);
}

/* 8C086C78: the ship's shadow: a sprite under the ship, its size the scale with a random pulse of up to 0.1, its
   alpha 120; nearer (20) or further (-2.5) by the marker's bit 0 */
void player_shadow_draw(Player *p)
{
    Float s;
    Uint32 flags;
    NJS_POINT2 sc;

    s = p->bank_in * (rand_f() * 0.1f + 1.1f);
    flags = p->side != 0 ? 0x810000 : 0;
    ((Uint8 *)&draw_color_a)[3] = 0x78;
    njPushMatrixEx();
    njTranslate(0, 0.0f, -0.5f, 0.0f);
    sc.x = s;
    sc.y = s;
    sprite_draw_here_nearer((p->blink & 1) != 0 ? 20.0f : -2.5f, flags | 0x20000000, 0x10904, &sc, 0);
    njPopMatrixEx();
}

/* 8C086DF8: the player's marker: sprite 0x11600 under the ship, then 0x11601 (player 1) or 0x11602 (player 2). It
   rises with the marker's count (to -4) and fades in over its first 15 counts */
void player_marker_draw(Player *p)
{
    Uint16 m = p->blink;
    Float y;

    njPushMatrixEx();
    y = (Float)m * 0.3f - 54.0f;
    if (y < -4.0f) y = -4.0f;
    if (m < 15) ((Uint8 *)&draw_color_a)[3] = (Uint8)(m * 17);
    else ((Uint8 *)&draw_color_a)[3] = 0xFF;
    njTranslate(0, 0.0f, y, 0.0f);
    sprite_draw_here_z(1.001f, 0x24000000, 0x11600, 0, 0);
    if (p->pl == 0) sprite_draw_here_z(1.001f, 0x24000000, 0x11601, 0, 0);
    else sprite_draw_here_z(1.001f, 0x24000000, 0x11602, 0, 0);
    njPopMatrixEx();
}

/* 8C08705C: a player's direction byte and its edges cleared, and his ship's buttons, timers and latches */
void player_clear_input(Uint32 pl)
{
    Player *p;

    pl &= 0xFF;
    player_dir_q[pl * 2 + 1] = 0;
    player_dir_q[pl * 2] = 0;
    p = SHIP(pl);
    p->b2_timer = 0;
    p->b1_timer = 0;
    p->buttons = 0;
    p->b2_released = 0;
    p->latch = 0;
}

/* 8C0870A8: a player's pad to his direction byte, in player_dir_q (its rising edges go after it). The stick:
   bits 1 up, 2 down, 4 left, 8 right, or with the stage's rotate left 2, right 1, up 4, down 8. Bit 0x10 B1 held,
   0x20 B2 released (after its window), 0x40 a bomb press. The ship's buttons keep their windows between frames:
   B1 and B2 each open for 2 frames at a press (buttons bits 0 and 1); both at once is the bomb. */
void player_input_q(Player *p)
{
    Uint8 bVar2;
    Uint32 dir = 0;
    Uint32 pl = (Uint8)p->pl;
    Pad *pad = pad1_q[pl];
    Uint32 on = pad->on;
    Uint32 off = pad->off;
    Uint32 pressed = pad->pressed;
    Uint8 old;

    if ((on & 1) != 0) on |= 6;
    if ((off & 1) != 0) off |= 6;
    if ((pressed & 1) != 0) pressed |= 6;
    old = player_dir_q[pl * 2];
    if (((p->flags0 | p->flags1) & 1) == 0) {
        if (stage_state_q.rotate[pl] == 0) {
            if ((on & 0x40) != 0) dir = 4;
            if ((on & 0x80) != 0) dir |= 8;
            if ((on & 0x10) != 0) dir |= 1;
            if ((on & 0x20) != 0) dir |= 2;
        } else {
            if ((on & 0x40) != 0) dir = 2;
            if ((on & 0x80) != 0) dir |= 1;
            if ((on & 0x10) != 0) dir |= 4;
            if ((on & 0x20) != 0) dir |= 8;
        }
    }
    if (((p->flags0 | p->flags1) & 2) == 0) {
        if (p->b1_timer == 0) {
            if ((DAT_8c0e029c[KEY_B1(pl)] & pressed) != 0) {
                p->b1_timer = 2;
                p->buttons |= 1;
            }
        } else {
            bVar2 = p->b1_timer - 1;
            p->b1_timer = bVar2;
            if (bVar2 == 0) p->buttons &= 0xFE;
        }
        if (p->b2_timer == 0) {
            if ((DAT_8c0e029c[KEY_B2(pl)] & pressed) != 0) {
                p->b2_timer = 2;
                p->buttons |= 2;
            }
        } else {
            bVar2 = p->b2_timer - 1;
            p->b2_timer = bVar2;
            if (bVar2 == 0) {
                p->buttons &= 0xFD;
                p->b2_released = 1;
            }
        }
        if (KEY_BOMB(pl) == 8) {
            if (p->buttons == 3) {
                dir |= PLAYER_BOMB;
                p->latch = 1;
                p->buttons = 0;
                p->b2_timer = 0;
                p->b1_timer = 0;
            }
        } else if ((pressed & DAT_8c0e029c[KEY_BOMB(pl)]) != 0) {
            dir |= PLAYER_BOMB;
        }
        if (p->latch == 0) {
            if (p->b2_released != 0) {
                dir |= PLAYER_B2;
                p->latch = 1;
                p->b2_released = 0;
            }
        } else if ((DAT_8c0e029c[KEY_B2(pl)] & off) != 0) {
            p->latch = 0;
        }
        if ((DAT_8c0e029c[KEY_B1(pl)] & on) != 0) dir |= PLAYER_B1;
    }
    if ((p->flags1 & 0x40) != 0) dir &= 0xAF;
    player_dir_q[pl * 2] = dir;
    player_dir_q[pl * 2 + 1] = ~old & dir;
}

/* 8C0872E8: the effect of a ship when it comes in: an emitter of 31 sprites at the ship's place, its
   block made here on the stack (the colour 1, the size and the fade of the game's constants); its
   flags by the side (7, or 4 for side 1) */
void player_effect_create(Uint32 pl)
{
    SpawnBlock s;
    Player *p = SHIP(pl & 0xFF);

    s.col[0] = 1.0f;
    s.col[1] = 1.0f;
    s.col[2] = 1.0f;
    s.col[3] = 1.0f;
    s.pos = (NJS_POINT3 *)p->pos;
    s.z44 = 0;
    s.zero = &s.z44;
    s.c2 = &s.col[2];
    s.c0 = &s.col[0];
    s.f20 = 0.0f;
    s.f24 = 1.28f;
    s.f28 = 8.0f;
    s.f2c = 1.2f;
    s.f30 = 1.0f;
    s.f34 = 0.0f;
    s.flags = (p->side == 0 ? 7 : 4) << 16 | 0x1800000;
    s.b3c = 0;
    s.s3e = -7;
    s.b40 = 0xFF;
    s.s42 = 0;
    s.z48 = 0;
    s.z4c = 0;
    FUN_8c08caa0(&s.pos, 0x1F);
}

/* 8C0873C8: a ship's side: its part +0x9E is 0x60 (side 0) or 0x50 (side 1) and its part +0xF6 1 or 2 (with 8 for
   player 2); the stage keeps the side as unk_02[2 + pl] (8C1E7D28) */
void player_mode_set(Player *p)
{
    if (p->side == 0) {
        p->mode = 0x60;
        p->part_b[2] = 1;
    } else if (p->side == 1) {
        p->mode = 0x50;
        p->part_b[2] = 2;
    }
    if (p->pl != 0) p->part_b[2] |= 8;
    stage_state_q.unk_02[2 + (Uint8)p->pl] = p->side;
}
