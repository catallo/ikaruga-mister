/* s1_intro.c: stage 1's opening. intro_begin (the script's call) sets the stage's position and the ships. The
   director (intro_update, a task on list 5) does the rest: its state 0 waits for position 1050, then plays the
   sound, puts the stage's speed and the ships at their places and starts them flying in (tweens); state 1 (1125)
   moves them out and the camera on; state 2 waits for the camera, then ends one stage event; state 3 ends the task
   at frame 500. Beside that run, by frame: the ships' roll (192 an angle a frame), the lights of the glow (from
   frame 100), the fog (from frame 0, then at 270 to white), the spins (91 to 279) and the stars (from 251). */
#include "sdk.h"
#include "task.h"
#include "game.h"
#include "script.h"
#include "player_update.h"
#include "tween.h"
#include "fog_lerp.h"
#include "sound.h"
#include "screen.h"
#include "fog.h"
#include "light.h"
#include "ikmath.h"
#include "path.h"
#include "sprite.h"
#include "sprite2d.h"
#include "spin_fx.h"
#include "ship_fx.h"
#include "stage_end.h"
#include "s1_intro.h"

typedef struct Col3 {
    Float v[3];
} Col3;

extern NJS_POINT2 DAT_8c0e7328;             /* 8C0E7328: the stars' scale */
extern NJS_POINT3 DAT_8c0e7330[2];          /* 8C0E7330: where the ship of each start place goes in */
extern NJS_POINT3 DAT_8c0e7348;             /* 8C0E7348: the glow's place (turned by the camera) */
extern Col3 DAT_8c0e7354;                   /* 8C0E7354: the first light's colour */
extern Col3 DAT_8c0e7360[2];                /* 8C0E7360: the second light's colour, by frame */
extern Float rand_f(void);                  /* 8C07954C */
extern void players_dec_26(void);
extern Sint32 rand16(void);                 /* 8C079530 */
extern Tween *cam_move(Uint32 frames);      /* 8C08A0C4 (camera.h's StageCamWork clashes with script.h's StageCam) */
extern void FUN_8c09e7a0(void);             /* 8C09E7A0 */

/* 8C09EC6C: the banner's draw: three sprites (0x40100-2) at its place, with its alpha */
void intro_banner_draw(void *work)
{
    IntroBanner *w = work;

    ((Uint8 *)&draw_color_a)[3] = w->alpha;
    sprite_draw_pos(0x21000000, 0x40100, (SpritePos *)w, 0);
    sprite_draw_pos(0x21000000, 0x40101, (SpritePos *)w, 0);
    sprite_draw_pos(0x21000000, 0x40102, (SpritePos *)w, 0);
}

/* 8C09ECD8: the banner's update: fades in by 15 a frame, holds 181 frames, fades out and ends */
void intro_banner_update(void *work)
{
    IntroBanner *w = work;
    Uint16 n;

    if (w->state == 0) {
        if (w->alpha < 0xFF) {
            w->alpha += 15;
        } else {
            w->state++;
        }
    } else if (w->state != 1) {
        if (w->state != 2) {
            return;
        }
        w->alpha -= 15;
        if (w->alpha == 0) {
            task_end(w);
            return;
        }
        return;
    }
    n = w->count;
    w->count = n + 1;
    if (n > 180) {
        w->state++;
    }
}

/* 8C09ED44: makes the banner (list 0, work 0x10) at (252, 240) and plays sound 0x109 */
void intro_banner_create(void)
{
    IntroBanner *w;

    w = task_create(intro_banner_update, intro_banner_draw, 0x10, 0);
    if (w != 0) {
        w->x = 252.0f;
        w->y = 240.0f;
        w->z = 1.0019f;
        w->state = 0;
        w->count = 0;
        w->alpha = 0;
    }
    snd_midi_play(0, 0x109);
}

/* 8C09EDAC: a star's draw: sprite 0x10A02 at its place, turned a quarter about x, with its alpha */
void intro_star_draw(void *work)
{
    IntroStar *w = work;

    njPushMatrixEx();
    njTranslateEx(&w->pos);
    njRotateX(0, 0x4000);
    ((Uint8 *)&draw_color_a)[3] = w->alpha;
    sprite_draw_3d(0x21000000, 0x10A02, &DAT_8c0e7328, 0);
    njPopMatrixEx();
}

/* 8C09EE18: a star's update: z by its speed; it ends when z is below 0 */
void intro_star_update(void *work)
{
    IntroStar *w = work;

    w->pos.z = w->pos.z + w->speed;
    if (w->pos.z < 0.0f) {
        task_end(w);
    }
}

/* 8C09EE44: makes a star (list 0, work 0x14) at a random place within +-scale, at z, flying in by 1.25 to 6.25 */
void intro_star_create(Uint8 alpha, Float z, Float scale)
{
    IntroStar *w;

    w = task_create(intro_star_update, intro_star_draw, 0x14, 0);
    if (w != 0) {
        w->pos.x = scale * rand_f();
        w->pos.y = scale * rand_f();
        w->pos.z = z;
        w->speed = rand_f() * 5.0f - 6.25f;
        w->alpha = alpha;
    }
}

/* 8C09EEC4: the script's call: the stage at position 575.2, speed 1.6; the camera on; each ship that plays is
   lowered to -15, its charge made and its flags 0x20 and 3 cleared */
void intro_begin(void)
{
    stage_state_q.pos = 575.19995f;
    stage_state_q.speed = 1.6f;
    stage_state_q.speed_to = 1.6f;
    DAT_8c1e7e90->on = 1;
    if ((U8(DAT_8c174e4c) & 1) != 0) {
        ships_q[0]->pos[1] = -15.0f;
        ships_q[0]->flags1 &= ~0x20;
        charge_create(0);
        ships_q[0]->flags1 = (Uint32)(Sint8)ships_q[0]->flags1 >> 2 << 2;
    }
    if ((U8(DAT_8c174e4c) & 2) != 0) {
        ships_q[1]->pos[1] = -15.0f;
        ships_q[1]->flags1 &= ~0x20;
        charge_create(1);
        ships_q[1]->flags1 = (Uint32)(Sint8)ships_q[1]->flags1 >> 2 << 2;
    }
    DAT_8c174e50 = 0;
}

/* 8C09EF80: the opening's director (see the top of the file) */
void intro_update(void *work)
{
    IntroTask *w = work;
    NJS_POINT3 lpos, lout;
    Col3 lcol, lcols[2];
    Angle ax, ay;
    Float sc;
    Sint32 r, g, b;

    if (w->delay != 0) {
        w->delay--;
        if (w->delay == 0) {
            FUN_8c09e7a0();
            fade_start(0, 0, 0, 0, 120);
        }
        return;
    }
    if (w->state == 0) {
        if (w->dist > 1050.0f) {
            snd_midi_play(0, 0x10);
            w->dist = 1052.0f;
            stage_state_q.speed = 16.0f;
            stage_state_q.speed_to = 16.0f;
            stage_state_q.speed_to = 1.6f;
            stage_state_q.accel = 0.4f;
            if ((DAT_8c174e4c & 1) != 0) {
                w->pl[0] = 0;
            } else {
                w->pl[0] = -1;
            }
            if ((DAT_8c174e4c & 2) == 0) {
                w->pl[1] = -1;
            } else if ((DAT_8c174e4c & 1) != 0) {
                w->pl[1] = 1;
            } else {
                w->pl[1] = 0;
            }
            if (w->pl[0] >= 0) {
                ships_q[0]->pos[0] = DAT_8c0e7330[w->pl[0]].x;
                ships_q[0]->pos[1] = DAT_8c0e7330[w->pl[0]].y;
                ships_q[0]->pos[2] = DAT_8c0e7330[w->pl[0]].z;
                ships_q[0]->flags1 &= ~4;
                tween_float_start(10.0f, 0, 0, &ships_q[0]->pos[1], 60);
            }
            if (w->pl[1] >= 0) {
                ships_q[1]->pos[0] = DAT_8c0e7330[w->pl[1]].x;
                ships_q[1]->pos[1] = DAT_8c0e7330[w->pl[1]].y;
                ships_q[1]->pos[2] = DAT_8c0e7330[w->pl[1]].z;
                ships_q[1]->flags1 &= ~4;
                tween_float_start(20.0f, 0, 0, &ships_q[1]->pos[1], 60);
            }
            DAT_8c174e50 = 3;
            w->state++;
            w->ship_state++;
        }
    } else if (w->state == 1) {
        if (w->dist > 1125.0f) {
            if (g_attract_q == 0) {
                snd_midi_speed(snd_midi_play_wait(0, 1), -136, 0);
            }
            if (w->pl[0] >= 0) {
                tween_float_start(-12.5f, 0, 0, &ships_q[0]->pos[0], 180);
                tween_float_start(-15.0f, 0, 0, &ships_q[0]->pos[1], 120);
            }
            if (w->pl[1] >= 0) {
                tween_float_start(12.5f, 0, 0, &ships_q[1]->pos[0], 180);
                tween_float_start(-15.0f, 0, 0, &ships_q[1]->pos[1], 120);
            }
            cam_move(180);
            w->state++;
        }
    } else if (w->state == 2) {
        if (DAT_8c1e7e90->unk_01[0] == 0) {
            players_dec_26();
            w->state++;
        }
    } else if (w->state == 3 && w->timer == 500) {
        task_end(w);
        return;
    }
    if (w->ship_state == 1) {
        w->ship_ang += 192;
        if (w->ship_ang < 0x4000) {
            if (w->pl[0] >= 0) {
                ships_q[0]->rot_z = (Sint32)((1.0f - njSin(w->ship_ang)) * 196608.0f);
            }
        } else {
            ships_q[0]->rot_z = 0;
        }
        if (w->ship_ang < 0x6000) {
            if (w->pl[0] < 0) {
                if (w->ship_ang < 0x4000) {
                    ships_q[1]->rot_z = (Sint32)((1.0f - njSin(w->ship_ang)) * 196608.0f);
                } else {
                    ships_q[1]->rot_z = 0;
                }
            } else if (w->ship_ang > 0x2000 && w->pl[1] >= 0) {
                ships_q[1]->rot_z = (Sint32)((1.0f - njSin(w->ship_ang - 0x2000)) * 131072.0f);
            }
        } else {
            ships_q[1]->rot_z = 0;
            w->ship_ang = 0;
            w->ship_state++;
        }
    }
    if (w->flash_state == 0) {
        if (w->timer == 100) {
            w->flash_b = 2.0f;
            w->glow = 0.0f;
            w->flash_state++;
        }
    } else if (w->flash_state == 1) {
        if (w->timer == 0x127) {
            w->flash_b = 0.0f;
            w->flash_state++;
        } else {
            if (w->flash_b < 4.0f) {
                w->flash_b = w->flash_b + 0.0075f;
            }
            w->flash_a = w->flash_b * 0.075f;
            if (w->flash_alpha < 0xFE) {
                w->flash_alpha++;
            } else {
                w->flash_alpha = 0xFF;
            }
        }
        lpos = DAT_8c0e7348;
        lcol = DAT_8c0e7354;
        lcols[0] = DAT_8c0e7360[0];
        lcols[1] = DAT_8c0e7360[1];
        if (50.0f > w->glow) {
            w->glow = w->glow + 1.0f;
        } else {
            w->glow = w->glow + 5.0f;
        }
        njPushMatrixEx();
        njSetMatrix(0, (Float (*)[16])((Uint8 *)DAT_8c1e7e90 + 0x30));
        calc_point_rot(&lpos, &lout);
        njPopMatrixEx();
        light_add(0, &lout, lcol.v, w->glow * 2.0f, w->glow * 4.0f);
        light_add(0, &lout, lcols[g_frame_run & 1].v, w->glow, w->glow * 2.0f);
    }
    if (w->glow_on == 0) {
        if (w->timer == 0x10E) {
            w->glow_on = 1;
            w->glow_dir = 15.0f;
        }
    } else {
        w->glow_dir = w->glow_dir - 0.75f;
        if (w->glow_dir <= 2.0f) {
            w->glow_on = 0;
        }
    }
    if (w->fog_state == 0) {
        if (w->timer == 0) {
            w->fog_to_near = FOG_STATE.range_near;
            w->fog_from_near = FOG_STATE.range_near;
            w->fog_to_far = FOG_STATE.range_far;
            w->fog_from_far = FOG_STATE.range_far;
            w->fog_to_rgb[0] = FOG_STATE.rgb[0];
            w->fog_from_rgb[0] = FOG_STATE.rgb[0];
            w->fog_to_rgb[1] = FOG_STATE.rgb[1];
            w->fog_from_rgb[1] = FOG_STATE.rgb[1];
            w->fog_to_rgb[2] = FOG_STATE.rgb[2];
            w->fog_from_rgb[2] = FOG_STATE.rgb[2];
            w->fog_t = 0.0f;
            w->fog_state++;
        }
    } else if (w->fog_state == 1) {
        if (w->timer == 0x10E) {
            w->fog_to_near = -1.0f;
            w->fog_to_far = -16.0f;
            w->fog_to_rgb[0] = 0xFF;
            w->fog_to_rgb[1] = 0xFF;
            w->fog_to_rgb[2] = 0xFF;
            w->fog_state++;
        }
    } else if (w->fog_state == 2) {
        if (1.0f > w->fog_t) {
            if (0.95f > w->fog_t) {
                w->fog_t = w->fog_t + 0.19f;
            } else {
                w->fog_t = w->fog_t + 0.0025f;
            }
        } else {
            w->fog_to_near = w->fog_from_near;
            w->fog_to_far = w->fog_from_far;
            w->fog_to_rgb[0] = w->fog_from_rgb[0];
            w->fog_to_rgb[1] = w->fog_from_rgb[1];
            w->fog_to_rgb[2] = w->fog_from_rgb[2];
            w->fog_from_near = -1.0f;
            w->fog_from_far = -16.0f;
            w->fog_from_rgb[0] = 0xFF;
            w->fog_from_rgb[1] = 0xFF;
            w->fog_from_rgb[2] = 0xFF;
            w->spin_stop = 1;
            stage_end_set(0);
            w->fog_t = 0.0f;
            w->fog_state++;
            w->light_from.ax = 0x8000;
            w->light_from.ay = 0;
            w->light_from.r = 0.85f;
            w->light_from.g = 1.0f;
            w->light_from.b = 1.0f;
            w->light_from.inten = 1.0f;
            w->light_from.ambient = 1.0f;
            w->light_from.mr = 1.0f;
            w->light_from.mg = 1.0f;
            w->light_from.mb = 1.0f;
            w->light_from.ar = 1.0f;
            w->light_from.ag = 1.0f;
            w->light_from.ab = 1.0f;
            w->light_to.ax = 0xF380;
            w->light_to.ay = 0xC000;
            w->light_to.r = 1.0f;
            w->light_to.g = 1.0f;
            w->light_to.b = 1.0f;
            w->light_to.inten = 1.0f;
            w->light_to.ambient = 0.25f;
            w->light_to.mr = 1.0f;
            w->light_to.mg = 1.0f;
            w->light_to.mb = 1.0f;
            w->light_to.ar = 0.5f;
            w->light_to.ag = 0.4f;
            w->light_to.ab = 0.3f;
        }
    } else if (w->fog_state == 3) {
        if (0.08f > w->fog_t) {
            w->fog_t = w->fog_t + 0.00125f;
        } else if (1.0f > w->fog_t) {
            w->fog_t = w->fog_t + 0.0075f;
            if (w->fog_t > 1.0f) {
                w->fog_t = 1.0f;
            }
        }
        light_lerp(w->fog_t, &w->light_from, &w->light_to);
    }
    r = (Sint32)((1.0f - w->fog_t) * (Float)w->fog_from_rgb[0] + w->fog_t * (Float)w->fog_to_rgb[0]);
    g = (Sint32)((1.0f - w->fog_t) * (Float)w->fog_from_rgb[1] + w->fog_t * (Float)w->fog_to_rgb[1]);
    b = (Sint32)((1.0f - w->fog_t) * (Float)w->fog_from_rgb[2] + w->fog_t * (Float)w->fog_to_rgb[2]);
    fog_range((1.0f - w->fog_t) * w->fog_from_near + w->fog_t * w->fog_to_near,
              (1.0f - w->fog_t) * w->fog_from_far + w->fog_t * w->fog_to_far);
    fog_color(r, g, b);
    if (w->timer > 0x5A && w->timer < 0x118) {
        if (w->spin_b > 0.075f) {
            w->spin_b = w->spin_b - 0.00125f;
        }
        if (w->spin_c < 0.0175f) {
            w->spin_c = w->spin_c + 6.25e-05f;
        }
        w->spin_a = w->spin_a + 2.25f;
        ax = (rand16() & 0x1FFF) - 0x1000;
        ay = (rand16() & 0x1FFF) - 0x1000;
        sc = w->spin_b + 0.015f * rand_f();
        if ((w->timer & 1) != 0) {
            spin_create(0, w->spin_a, w->spin_c * 0.75f, sc, w, &w->spin_stop,
                        w->spin_matrix, ax, ay);
        }
    }
    if (w->star_alpha != 0 && w->timer > 0xFA) {
        if (20.0f < w->star_scale) {
            w->star_scale = w->star_scale - 0.125f;
        }
        if (w->timer > 0x154) {
            w->star_alpha = w->star_alpha - 2;
        }
        intro_star_create(w->star_alpha, stage_state_q.path_pos.z + 100.0f, w->star_scale);
        intro_star_create(w->star_alpha, stage_state_q.path_pos.z + 100.0f, w->star_scale);
    }
    if (w->state >= 1) {
        if (w->blend < 1.0f) {
            w->blend = w->blend + 0.04f;
            if (w->blend > 1.0f) {
                w->blend = 1.0f;
            }
        }
        if (w->speed > 0.0f) {
            w->speed = w->speed - 0.03f;
            if (w->speed < 0.0f) {
                w->speed = 0.0f;
            }
        }
    }
    w->dist = w->dist + w->speed;
    if (w->dist > w->path->length) {
        w->dist = w->path->length;
    }
    path_eval(w->path, w->dist, &w->pos, w->ang, &w->extra);
    if (w->blend > 0.0f) {
        points_to_angles(&w->pos, &stage_state_q.path_pos, &ax, &ay);
        w->ang[0] = (Sint32)((Float)ax * w->blend + (Float)w->ang[0] * (1.0f - w->blend));
        w->ang[1] = (Sint32)((Float)ay * w->blend + (Float)w->ang[1] * (1.0f - w->blend));
    }
    w->timer++;
}
