/* flare_fx.c: the flare that gathers at a player's ship: a glow, two crossed sprites and a line, with spins
   (spin_fx.c) thrown out round it. Six states: it gathers (0, 1), closes in (2, 3), waits (4) and fades (5). */
#include "sdk.h"
#include "task.h"
#include "sprite.h"
#include "ikmath.h"
#include "game.h"
#include "sound.h"
#include "player_update.h"
#include "spin_fx.h"
#include "flare_fx.h"

extern Float rand_f(void);                             /* 8C07954C: -1 to 1 */
extern Sint32 rand16(void);                            /* 8C079530 */

/* 8C08D908: the flare's draw: its place (the matrix and its offset); while its glow alpha is set, the big sprite
   (scaled by chance) and, if the line's alpha is set, a sprite that points at the screen's middle; the glow; then
   the two crossed sprites in state 3 and up */
void flare_draw(void *work)
{
    Flare *w = work;
    Uint32 flags;
    NJS_POINT2 sc, sc2, sc3;
    NJS_POINT2 screen;
    Sint32 ang;
    Float f;
    Uint32 alpha;

    njPushMatrixEx();
    njSetMatrix(0, w->matrix);
    flags = 0x01000000;
    flags |= (ships_q[w->player]->side == 0) ? 0x870000 : 0x840000;
    njTranslateEx(&w->pos);
    njPushMatrixEx();
    njTranslate(0, 0.0f, 0.0f, -1.5f);
    njGetMatrix(&w->matrix_out);
    if (w->alpha_glow != 0) {
        ((Uint8 *)&draw_color_a)[3] = w->alpha_glow;
        f = w->scale * (rand_f() * 0.25f + 1.0f);
        sc.x = f;
        sc.y = f;
        if (g_mode_prev == 6 || g_mode_prev == 8 || g_mode_prev == 10) {
            sprite_draw_here_z(1.001f, flags | 0x20000002, 0x10A02, &sc, 0);
        } else {
            sprite_draw_here_nearer(0.75f, flags | 0x20000002, 0x10A02, &sc, 0);
        }
        if (w->alpha_line != 0) {
            {
                NJS_POINT3 origin = { 0.0f, 0.0f, 0.0f };
                calc_screen(&origin, &screen);
            }
            screen.x = screen.x - 320.0f;
            screen.y = screen.y - 240.0f;
            if (g_mode_prev == 10 && screen.x < 0.0f) {
                screen.x = screen.x * -0.125f;
            }
            ang = (Sint32)(atan2f(-screen.x, screen.y) * 10430.381f);
            if (w->state < 1) {
                w->angle = ang;
            } else {
                w->angle = (Sint32)((Float)w->angle * 0.8f + (Float)ang * 0.2f);
            }
            if ((g_frame_run & 1) != 0) {
                f = w->line_scale;
                alpha = w->alpha_line;
            } else {
                alpha = w->alpha_line;
                f = w->line_scale * (rand_f() * 0.025f + 1.0125f);
            }
            sc2.x = f;
            sc2.y = f;
            if (ships_q[w->player]->side == 0) {
                alpha = (Uint8)alpha >> 1;
            }
            ((Uint8 *)&draw_color_a)[3] = alpha;
            if (g_mode_prev == 6 || g_mode_prev == 8 || g_mode_prev == 10) {
                sprite_draw_here_z(1.001f, flags | 0x20000002, 0x10800, &sc2, w->angle);
            } else {
                sprite_draw_here_nearer(0.755f, flags | 0x20000002, 0x10800, &sc2, w->angle);
            }
        }
    }
    njPopMatrixEx();
    if (w->glow > 0.0f) {
        njPushMatrixEx();
        if (g_mode_prev == 6 || g_mode_prev == 8 || g_mode_prev == 10) {
            f = w->glow * 17.5f;
            sc3.x = f;
            sc3.y = f;
            njTranslate(0, 0.0f, 0.0f, -1.125f);
            sprite_draw_here_z(1.001f, flags, 0x10900, &sc3, 0);
        } else {
            f = w->glow * 1.75f;
            sc3.x = f;
            sc3.y = f;
            njTranslate(0, 0.0f, 0.0f, -1.125f);
            sprite_draw_3d(flags | 0x100, 0x10900, &sc3, 0);
        }
        njPopMatrixEx();
    }
    njTranslate(0, 0.0f, 0.0f, w->size[1] * 9.25f + -1.5f);
    if (w->state > 2) {
        ((Uint8 *)&draw_color_a)[3] = w->alpha_cross;
        flags |= 0x20000000;
        njRotateX(0, -0x4000);
        sprite_draw_3d(flags, w->sprite, (NJS_POINT2 *)w->size, 0);
        njRotateY(0, 0x4000);
        sprite_draw_3d(flags, w->sprite, (NJS_POINT2 *)w->size, 0);
    }
    njPopMatrixEx();
}

/* 8C08DDC0: the flare's update: ends with its owner. State 0 (and 1, which it goes on into): after frame 120 the
   first spins' numbers rise and it throws spins, after frame 180 the second ones, from the frame 150 a sound;
   state 1 adds to the glow, from frame 60 the glow alpha, from 120 the line's; 2 and 3: the sprites close in;
   4: waits; 5: the glow and the sprites shrink and the cross fades; then the frame, tick and sprite go on */
void flare_update(void *work)
{
    Flare *w = work;
    Sint32 a, b;
    Sint32 step;
    Task *owner = (Task *)w->owner - 1;

    if (owner->dying != 0) {
        task_end(w);
        return;
    }
    switch (w->state) {
    case 0:
        if (w->frames == 150) {
            snd_midi_play(0, 22);
        }
        if (w->frames > 120) {
            if (w->spin_a_scale < 0.015f) {
                w->spin_a_scale = w->spin_a_scale + 0.00025f;
            }
            if (w->spin_a < 2.5f) {
                w->spin_a = w->spin_a + 0.025f;
            }
            if (w->line_grow < 0.0075f) {
                w->line_grow = w->line_grow + 0.000375f;
            }
            w->spin_a_decay = w->spin_a_decay + 7.5e-06f;
            if (w->frames < 160) {
                a = (rand16() & 0x7FFF) - 0x4000;
                b = (rand16() & 0x7FFF) - 0x4000;
            } else if (w->frames < 200) {
                a = (rand16() & 0x3FFF) - 0x2000;
                b = (rand16() & 0x3FFF) - 0x2000;
            } else {
                a = (rand16() & 0x1FFF) - 0x1000;
                b = (rand16() & 0x1FFF) - 0x1000;
            }
            spin_create_for(w->player, w->spin_a + rand_f() * 5.0f, w->spin_a_decay, w->spin_a_scale, w,
                            &w->spin_stop, w->matrix_out, a, b);
            if (w->frames > 180) {
                if (w->spin_b_scale < 0.03f) {
                    w->spin_b_scale = w->spin_b_scale + 0.0003f;
                }
                if (w->spin_b_decay < 0.025f) {
                    w->spin_b_decay = w->spin_b_decay + 2.5e-06f;
                }
                if (w->spin_b < 5.0f) {
                    w->spin_b = w->spin_b + 0.125f;
                }
                spin_create_for(w->player, w->spin_b + rand_f() * 5.0f, w->spin_b_decay, w->spin_b_scale, w,
                                &w->spin_stop, w->matrix_out, 0, 0);
            }
        }
        /* falls into state 1's */
    case 1:
        if (w->state == 1) {
            w->glow = w->glow + 0.0005f;
        }
        if (w->frames > 60) {
            w->alpha_glow++;
        }
        if (w->frames > 120) {
            if (g_mode_prev == 8) {
                step = 5;
            } else if (g_mode_prev == 9) {
                step = 2;
            } else {
                step = 4;
            }
            if (w->alpha_line < 0xFF - step) {
                w->alpha_line += step;
            } else {
                w->alpha_line = 0xFF;
            }
        }
        break;
    case 2:
        w->glow = 1.0f;
        w->alpha_glow = 0;
        w->scale = 0.0f;
        w->alpha_line = 0;
        w->line_scale = 0.0f;
        w->state++;
        /* falls into state 3's */
    case 3:
        w->size[0] = w->size[0] - 0.005f;
        w->size[1] = w->size[1] + 0.005f;
        if (w->size[0] < 0.1f) {
            w->size[0] = 0.1f;
            w->size[1] = 0.75f;
            w->frames = 0;
            w->state++;
        }
        if (w->glow > 0.0f) {
            w->glow = w->glow * 0.925f;
            if (w->glow < w->glow_min) {
                w->glow = w->glow_min;
            }
        }
        break;
    case 4:
        if (w->frames > w->hold) {
            w->state++;
        }
        break;
    case 5:
        if (w->glow > 0.0f) {
            w->glow = w->glow * 0.925f;
            if (w->glow < 0.001f) {
                w->glow = 0.0f;
            }
        }
        w->size[0] = w->size[0] - 0.001f;
        w->size[1] = w->size[1] - 0.0075f;
        if (w->size[0] < 0.05f) {
            if (w->alpha_cross > 4) {
                w->alpha_cross -= 4;
            } else {
                task_end(w);
            }
            return;
        }
        break;
    }
    w->line_scale = w->line_scale + w->line_grow;
    w->frames++;
    w->tick++;
    w->sprite = ((w->tick >> 1) & 3) + 0x1050C;
}

/* 8C08E2E0: makes a flare (task flare_update/flare_draw, work 0x9C, list 2) for a player's ship (flags bit 0x80),
   in the matrix, at a place that depends on the scene and flags bit 0 (the left or the right) */
Flare *flare_create(Float glow_min, void *owner, void *matrix, Uint32 flags, Uint16 hold)
{
    Flare *w;

    w = task_create(flare_update, flare_draw, 0x9C, 2);
    if (w != 0) {
        w->owner = owner;
        w->matrix = matrix;
        w->player = (flags & 0x80) != 0 ? 1 : 0;
        if (g_mode_prev == 10) {
            if ((flags & 1) != 0) {
                w->pos.x = -2.25f;
                w->pos.y = 0.5f;
                w->pos.z = 3.0f;
            } else {
                w->pos.x = 1.75f;
                w->pos.y = 0.5f;
                w->pos.z = 3.25f;
            }
        } else {
            if ((flags & 1) != 0) {
                w->pos.x = -2.25f;
            } else {
                w->pos.x = 2.25f;
            }
            w->pos.z = 3.0f;
            w->pos.y = 0.5f;
        }
        w->size[0] = 0.75f;
        w->size[1] = 0.05f;
        w->hold = hold;
        w->glow_min = glow_min;
        w->sprite = 0x1050C;
        w->frames = 0;
        w->tick = 0;
        w->state = 0;
        w->alpha_cross = 0x7F;
        w->glow = 0.0f;
        w->spin_stop = 0;
        w->scale = 1.0f;
        w->alpha_glow = 0;
        w->line_scale = 0.75f;
        w->line_grow = 0.0f;
        w->alpha_line = 0;
        w->spin_a = 0.0f;
        w->spin_a_decay = 0.025f;
        w->spin_b = 0.0f;
        w->spin_a_scale = 0.0f;
        w->spin_b_decay = 0.025f;
        w->spin_b_scale = 0.0f;
    }
    return w;
}
