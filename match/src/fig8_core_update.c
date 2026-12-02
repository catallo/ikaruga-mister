/* fig8_core_update.c: the figure-eight's core's update (fig8_core_update.h). */
#include "sdk.h"
#include "ikmath.h"
#include "motion.h"
#include "sound.h"
#include "result.h"
#include "bullet.h"
#include "script.h"
#include "task.h"
#include "wave_fx.h"
#include "homer_fire.h"
#include "ring_bolt.h"
#include "ring_wave.h"
#include "ring_bolts.h"
#include "ship_aim.h"
#include "stage_objs_c.h"
#include "team_setting.h"
#include "fig8_arms.h"
#include "fig8_burst.h"
#include "fig8_core_update.h"

extern Uint8 DAT_8c174e18;                  /* 8C174E18: the setting (0 to 2) */
extern Uint8 DAT_8c114700[3];               /* 8C114700: frames between bolts, by the team */
extern Uint8 DAT_8c200e1c;                  /* 8C200E1C: set by the stage's script: the core fires a ring wave */
extern Float *DAT_8c200e18;                 /* 8C200E18: the core's place */
extern Uint32 rand16(void);                 /* 8C079530 */
extern Float rand_f(void);                  /* 8C07954C */
extern Sint32 __l_mods(Sint32 a, Sint32 b); /* the compiler's signed remainder (8C078228) */
extern void players_dec_26(void);           /* 8C08260C */

/* 8C0CB290: the core's update. State 0 sets it up (place 0, 0, -20, a view of its own) and goes on into 1, which waits for the
   stage's section 2, makes the boss timer and the music; 2 waits 90 frames and makes the stage's objects c; 3 flies it in
   (a blend of two places); 4 spins, makes objects d and, at frame 150, the ring wave; 5 and 6 and 7 the rings of bolts, the
   figure-eight burst and the arms phase; 8 is the timed fight (the shots' ring turns up to its limit) until the timer
   runs out; 9 and 10 take it up (the music fades, a life taken); 11 waits for the stage's section 4 and the end's rings
   (12). From state 11 on its place in the view is kept; while its shots are on, a ring of homing shots every five frames;
   while its bolts are on, a ring bolt every few frames by the team. */
void fig8_core_update(Fig8CoreWork *w)
{
    Float s, u;
    Uint8 lim[4];
    NJS_POINT3 in, p, vel;
    Sint32 i, k, a, n;
    Homer *h;

    switch (w->state) {
    case 0:
        w->glow = 0;
        w->shots_on = 0;
        w->shot_frame = 0;
        w->shot[5] = 0;
        w->shot[4] = 0;
        w->shot[3] = 0;
        w->shot[2] = 0;
        w->shot[1] = 0;
        w->shot[0] = 0;
        team_setting((Uint8 *)w);
        if (DAT_8c174e18 == 0) {
            w->shot_count = 4;
        } else {
            w->shot_count = 6;
        }
        w->spin_stop = 0;
        w->spin_offset = 2.5f;
        w->spin_decay = 0.0075f;
        w->firing = 0;
        w->fire_angle = rand16();
        w->gap = 0;
        w->fired = 0;
        w->x = 0.0f;
        w->y = 0.0f;
        w->z = -20.0f;
        w->angle_x = 0x2800;
        w->angle_y = 0;
        w->angle_z = 0xC00;
        w->from[0] = w->x;
        w->from[1] = w->y;
        w->from[2] = w->z;
        w->to[0] = 0.0f;
        w->to[1] = 22.5f;
        w->to[2] = 0.0f;
        w->port_music = -1;
        w->port_a = -1;
        w->port_b = -1;
        w->port_music = snd_midi_play((NJS_POINT3 *)&w->x, 0x100);
        w->blend = 0.0f;
        w->state++;
        /* falls into state 1 */
    case 1:
        if (stage_state_q.section == 2) {
            w->frame = 0;
            w->timer_start = 0;
            w->timer_end = 0;
            boss_timer_create(w, &w->timer_start, &w->timer_end, 60);
            snd_midi_play(0, 0x10B);
            w->state++;
        }
        break;
    case 2:
        w->frame++;
        if (w->frame > 90) {
            w->frame = 0;
            w->state++;
            stage_objs_c();
        }
        break;
    case 3:
        w->blend += 128.0f;
        if (32768.0f <= w->blend) {
            w->x = w->to[0];
            w->y = w->to[1];
            w->z = w->to[2];
            w->frame = 0;
            w->glow = 1;
            w->glow_frames = 0;
            w->glow_alpha = 0;
            w->glow_size = 0.5f;
            w->glow_scale = 0.0f;
            w->state++;
        } else {
            s = njCos((Sint32)w->blend) * 0.5f + 0.5f;
            u = 1.0f - s;
            w->x = w->from[0] * s + w->to[0] * u;
            w->y = w->from[1] * s + w->to[1] * u;
            w->z = w->to[2] * u + w->from[2] * s;
        }
        break;
    case 4:
        w->spin_offset += 0.0875f;
        if (w->spin_decay < 0.02f) {
            w->spin_decay += 0.000125f;
        }
        fig8_spins((Fig8Ctl *)w);
        if (w->glow_alpha < 0xFE) {
            w->glow_alpha += 2;
        }
        w->glow_size += 0.015f;
        if (w->frame == 90) {
            stage_objs_d();
        }
        w->frame++;
        if (w->frame >= 150) {
            w->timer_start = 1;
            w->frame = 0;
            w->unk_86[0] = 0;
            w->burst_phase = 0;
            w->arms_phase = 0;
            w->spin_stop = 1;
            ring_wave_c((Uint8 *)w);
            w->glow_alpha = 0xFF;
            w->glow_size = 2.25f;
            w->glow_scale = 15.0f;
            w->port_a = snd_midi_play((NJS_POINT3 *)&w->x, 0x104);
            w->state++;
        }
        break;
    case 5:
        ring_bolts_update((RingBolts *)w);
        if (w->glow_scale > 0.0f) {
            w->glow_scale -= 0.35f;
        }
        if (w->frame == 400) {
            w->firing = 1;
        }
        if (w->frame >= 0x4B0) {
            if (DAT_8c174e18 == 0) {
                w->shot_step = 0x1000;
            } else if (DAT_8c174e18 == 1) {
                w->shot_step = 0xF00;
            } else {
                w->shot_step = 0xE00;
            }
            w->shot_angle = aim_at_players(&w->x);
            w->shots_on = 1;
            wave_spawn(0x84, &w->x, 0, 0x3F, 1.5f, 1.0f, 20.0f);
            w->port_b = snd_midi_play((NJS_POINT3 *)&w->x, 0x105);
            w->frame = 0;
            w->state++;
        }
        break;
    case 6:
        fig8_burst_step((Fig8Burst *)w);
        if (w->frame >= 0x4B0) {
            if (w->burst_phase == 2) {
                w->firing = 0;
                w->frame = 0;
                w->state++;
            }
        }
        break;
    case 7:
        fig8_arms_step(w);
        if (w->frame >= 0x438) {
            snd_midi_play(0, 0x108);
            w->frame = 0;
            w->state++;
        }
        /* falls into state 8 */
    case 8:
        if (DAT_8c174e18 == 0) {
            n = 0x2000;
        } else {
            n = 0x1555;
        }
        if (w->shot_step < n) {
            if (DAT_8c174e18 == 0) {
                n = 10;
            } else {
                n = 5;
            }
            w->shot_step += n;
        } else {
            if ((stage_state_q.flags[6] & 4) != 0) {
                w->turn = 0;
            }
            if ((w->frame & 3) == 0) {
                if (w->arms_side == 0) {
                    if (w->turn > -0x1C0) {
                        w->turn--;
                    }
                } else if (w->turn < 0x1C0) {
                    w->turn++;
                }
            }
        }
        w->shot_angle += w->turn;
        if (w->timer_end != 0) {
            snd_midi_stop(w->port_a);
            w->port_a = -1;
            snd_midi_stop(w->port_b);
            w->port_b = -1;
            w->hit_on = 0;
            w->shots_on = 0;
            w->frame = 0;
            w->state++;
        }
        break;
    case 9:
        if (w->glow != 0) {
            w->glow_alpha -= 15;
            if (w->glow_alpha == 0) {
                w->glow = 0;
            }
        }
        w->frame++;
        if (w->frame >= 90) {
            snd_midi_vol(0, -127, 0x4000);
            w->frame = 0;
            w->state++;
            w->from[1] = w->y;
            w->from_angle = w->angle_x;
            w->to[1] = 57.5f;
            w->to_angle = 0x5000;
            w->blend = 0.0f;
            players_dec_26();
        }
        break;
    case 10:
        w->blend += 32.0f;
        if (32768.0f <= w->blend) {
            w->y = w->to[1];
            w->angle_x = w->to_angle;
            w->frame = 0;
            w->state++;
        } else {
            s = njCos((Sint32)w->blend) * 0.5f + 0.5f;
            u = 1.0f - s;
            w->y = w->from[1] * s + w->to[1] * u;
            w->angle_x = (Sint32)((Float)w->to_angle * u + (Float)w->from_angle * s);
        }
        break;
    case 11:
        if (DAT_8c200e1c != 0) {
            ring_wave_b((Uint8 *)w, 50.0f);
            DAT_8c200e1c = 0;
        }
        if (stage_state_q.section >= 4) {
            snd_midi_stop(w->port_music);
            w->port_music = -1;
            snd_stop_all();
            snd_midi_play(0, 0x103);
            snd_midi_play_wait(0, 9);
            ring_wave_a((Uint8 *)w, 50.0f);
            w->frame = 0;
            w->ring_speed = 3.75f;
            w->ring_gap = 6;
            w->no_models = 1;
            w->state++;
        }
        break;
    case 12:
        w->frame++;
        if (w->frame == (w->ring_gap >> 1)) {
            vel.x = 0.0f;
            vel.y = 6.0f;
            vel.z = 0.0f;
            bullet_ring(0x92, (NJS_POINT3 *)w->view, &vel, 15, 0.0f, w->ring_speed, w->ring_speed * 0.125f, 2.0f, 0.9625f);
            if (w->ring_gap < 12) {
                w->ring_speed -= 0.375f;
                w->ring_gap++;
            }
            w->frame = 0;
        }
        break;
    }
    if (w->state > 10) {
        njPushMatrixEx();
        njTranslateEx(&stage_state_q.path_pos);
        njRotateY(0, stage_state_q.path_ang[1]);
        njRotateX(0, stage_state_q.path_ang[0]);
        njRotateZ(0, -stage_state_q.path_extra);
        njRotateY(0, stage_state_q.path_ang[2]);
        in.x = w->x;
        in.y = 0.0f;
        in.z = -w->y;
        njCalcPointEx(&in, (NJS_POINT3 *)w->view);
        njPopMatrixEx();
    }
    if (w->shots_on != 0) {
        for (i = 0; i < w->shot_count; i++) {
            if (w->shot[i] != 0 && ((Task *)w->shot[i] - 1)->dying != 0) {
                w->shot[i] = 0;
            }
        }
        if (__l_mods(w->shot_frame, 5) == 0) {
            a = w->shot_angle - w->shot_step * (w->shot_count - 1);
            for (k = 0; k < w->shot_count; k++) {
                polar_point(5.0f, a, &p);
                p.x = w->x + p.x;
                p.y = w->y + p.y;
                p.z = 0.0f;
                h = homer_fire(1.75f, (k & 1) == 0 ? 0x22 : 0x11, &p, a, (Float *)w->shot[k]);
                if (w->shot[k] != 0) {
                    w->shot[k]->unk_a8 = (Sint32)h;
                }
                w->shot[k] = h;
                a += w->shot_step * 2;
            }
        }
        w->shot_frame++;
    }
    if (w->port_music != -1) {
        snd_midi_move(w->port_music, (NJS_POINT3 *)&w->x);
    }
    if (w->firing != 0) {
        lim[0] = DAT_8c114700[0];
        lim[1] = DAT_8c114700[1];
        lim[2] = DAT_8c114700[2];
        if (w->team != 3) {
            if (w->gap < lim[w->team]) {
                w->gap++;
            } else {
                n = (w->fired & 1) == 0 ? 0x22 : 0x11;
                i = rand16();
                k = rand16();
                a = (i & 0x7FFF) + (k & 0x3FFF) + w->fire_angle + 0x2000;
                w->fire_angle = a;
                ring_bolt_make(rand_f() * 1.75f + 2.0f, 0.725f, 0.025f, n, &w->x, a);
                w->fired++;
                w->gap = 0;
            }
        }
    }
    w->angle_y -= 0x40;
    motion_step(1, 0x40000, 0, &w->frame_a, 0.5f);
    motion_step(1, 0x40001, 0, &w->frame_b, 0.5f);
    motion_step(1, 0x40002, 0, &w->frame_c, 0.5f);
    if (w->glow != 0) {
        if ((w->glow_frames & 1) == 0) {
            w->glow_id = 0x10A00;
        }
        w->glow_frames++;
    }
    if ((stage_state_q.flags[6] & 4) != 0 && w->team < 3) {
        w->team++;
    }
    DAT_8c200e18 = &w->x;
}
