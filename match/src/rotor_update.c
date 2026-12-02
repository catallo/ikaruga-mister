/* rotor_update.c: the rotor's update (rotor.h, rotor.c has its make and draw): a state machine of 9 states. Its own
   file because it needs script.h (the stage's state), which clashes with camera.h that rotor_draw includes. */
#include "sdk.h"
#include "task.h"
#include "game.h"
#include "script.h"
#include "sound.h"
#include "player.h"
#include "result.h"
#include "bullet.h"
#include "body.h"
#include "hub.h"
#include "chain.h"
#include "boss_blast.h"
#include "rotor_shot.h"

extern Player *ships_q[2];                          /* 8C1E7E88: the ships' work, by player */
extern Uint8 play_mode;                             /* 8C174E4C: the players in play (3: both) */
extern Uint8 DAT_8c174e18;                          /* 8C174E18: the difficulty (0 to 2) */
extern Uint16 DAT_8c0f36d4[3];                      /* 8C0F36D4: the recoil limit's step by difficulty (16, 24, 32) */
extern Sint32 rand16(void);                         /* 8C079530 */
extern Float rand_f(void);                          /* 8C07954C */
extern void players_dec_26(void);                   /* 8C08260C */
extern Sint32 angle_diff(Uint32 a, Uint16 b);       /* 8C088B00 */

/* 8C0B42A8: the rotor's update, a state machine on w->state (0 to 8; 0 and 5 and 7 go on into the next state's code).
   0: its settings, its 14 shots, its four hubs and chain's owner values, its sound ports; 1: comes down to y 10;
   2: back to its place: it fades in (alpha, size) and turns in by njCos, then the boss timer (100 s) starts, the
   chain is made and the beams are armed; 3: sounds at its frames, 180 frames; 4: the fight: the beams (four lamps from
   the hubs, owner byte at +0x110), the spin speeds toward their limits (flipped at 3000 frames), the ship (the far
   one with two) steers its y; 5: the timer's end: sounds stop, the ships held, the bonus kept; 6: the bullets
   fly out for 315 frames, it spins up and sinks, sub_count to 16, at 180 frames the blast; 7: sounds stop; 8: it falls
   away, at y -150 it ends and players_dec_26. Then, whatever the state: the sound port, the spins, and the four hubs'
   places. */
void rotor_update(void *work)
{
    Rotor *w = work;
    NJS_POINT3 pt;
    NJS_POINT3 vel;
    Sint32 a, spin;
    Float f, x, y;
    Sint32 i;
    Uint32 t;
    Uint32 flags;
    Sint8 k;
    Uint8 alive;
    Float d0, d1;

    switch (w->state) {
    case 0:
        w->timer_flag = 0;
        w->timer_end = 0;
        w->alpha = -1.0f;
        w->size = 0.0f;
        w->flag_15 = 0;
        w->fade = 0;
        w->sub_count = 0;
        w->pos.x = 0.0f;
        w->pos.y = 120.0f;
        w->pos.z = -120.0f;
        w->open = 0;
        w->rot[0] = 0;
        w->rot[1] = -0x7800;
        w->rot[2] = 0;
        w->drift_z = 0.0f;
        w->drift_y = 0.0f;
        w->drift_x = 0.0f;
        w->spin = 0x2000;
        w->blade_base = 0;
        w->spin_b = 0;
        w->dir_a = 0;
        w->dir_b = 0;
        w->dir_c = 1;
        w->recoil[0] = 0;
        w->recoil[1] = 0;
        w->recoil[2] = 0;
        w->limit_a = 16;
        w->limit_b = 16;
        w->limit_c = 32;
        w->unk_44 = 0.25f;
        w->unk_40 = 0;
        w->timer = 0;
        w->state++;
        w->level = 14;
        w->left_a = 7;
        w->left_b = 7;
        for (i = 0; i < 14; i++) {
            rotor_shot_make(w, i & 1, i * 0x1249);
        }
        w->go = 0;
        hub_make((RingOwner *)w, 0, 0);
        hub_make((RingOwner *)w, 0x4000, 1);
        hub_make((RingOwner *)w, 0x8000, 0);
        hub_make((RingOwner *)w, 0xC000, 1);
        w->beams = -1;
        w->port_a = snd_midi_play(0, 0x106);
        w->port_b = -1;
        w->port_c = -1;
        w->port_d = -1;
        /* falls into state 1 */
    case 1:
        w->pos.y -= 0.35f;
        w->pos.z = -120.0f - stage_state_q.path_pos.y;
        w->rot[1] += 0x40;
        if (w->pos.y < 10.0f) {
            w->came[0] = w->pos.x;
            w->came[1] = w->pos.y;
            w->came[2] = w->pos.z;
            w->came_rot = w->rot[1];
            w->state++;
        }
        break;
    case 2:
        w->came[1] -= 0.35f;
        w->came[2] = -120.0f - stage_state_q.path_pos.y;
        w->came_rot += 0x40;
        if (w->alpha < 1.0f) {
            w->alpha += 0.02f;
        }
        if (w->open > 0x6000) {
            if (w->size < 1.0f) {
                w->size += 0.03125f;
            }
        }
        w->open += 0x100;
        if (w->open < 0x8000) {
            f = njCos(w->open);
            f = f * 0.5f + 0.5f;
            w->pos.x = w->came[0] * f;
            w->pos.y = w->came[1] * f;
            w->pos.z = w->came[2] * f;
            w->rot[1] = (Sint32)((Float)w->came_rot * f);
        } else {
            boss_timer_create(w, &w->timer_flag, &w->timer_end, 100);
            w->pos.z = 0.0f;
            w->pos.y = 0.0f;
            w->pos.x = 0.0f;
            w->rot[1] = 0;
            w->alpha = 1.0f;
            w->size = 1.0f;
            w->go = 1;
            chain_make((RingOwner *)w);
            w->state++;
        }
        break;
    case 3:
        if (w->timer == 30) {
            snd_shot_play(0, 0x105);
        } else if (w->timer == 115) {
            snd_shot_play(0, 0x106);
        } else if (w->timer == 130) {
            snd_shot_play(0, 0x107);
        }
        if (w->timer == 90) {
            snd_midi_stop(0);
        }
        if (w->timer == 120) {
            snd_midi_play_wait(0, 2);
        }
        if (w->timer++ > 180) {
            w->timer_flag = 1;
            w->timer = 0;
            w->state++;
        }
        break;
    case 4:
        if (stage_state_q.flags[6] & 4) {
            w->limit_b = w->limit_b >> 1;
            if (w->limit_b < 0x10) {
                w->limit_b = 0x10;
            }
            w->limit_c = w->limit_c >> 1;
            if (w->limit_c < 0x20) {
                w->limit_c = 0x20;
            }
        }
        if (w->timer_end == 0) {
            if (w->level == 0) {
                w->state++;
            } else {
                if (w->beams == -1) {
                    if (w->level < 7 || w->left_a == 0 || w->left_b == 0) {
                        w->beams = 0;
                        for (k = 0; k < 4; k++) {
                            lbeam_make(0.425f, 1, (k & 1) ? 0x11 : 0x22, (Sint32)w, (Sint32)&w->hub_pt[k],
                                       (Sint32)&w->hub_ang[k], (Sint32)&w->beams, 90);
                            w->port_d = snd_midi_play(&w->pos, 0x10A);
                        }
                        w->beam_time = 0;
                    } else {
                        w->limit_a = w->limit_b;
                    }
                } else if (w->beam_time > 0xB4) {
                    w->limit_a = (8 - w->level) * DAT_8c0f36d4[DAT_8c174e18] + 0x40;
                    if ((w->timer & 3) != 0) {
                        if (w->dir_a != 0) {
                            if (w->limit_a > w->recoil[0]) {
                                w->recoil[0]++;
                            } else if (w->limit_a < w->recoil[0]) {
                                w->recoil[0]--;
                            }
                        } else {
                            if (-(Sint32)w->limit_a < w->recoil[0]) {
                                w->recoil[0]--;
                            } else if (w->recoil[0] < -(Sint32)w->limit_a) {
                                w->recoil[0]++;
                            }
                        }
                    }
                    a = angle_diff(w->spin, w->blade_base);
                    if (a < 0) {
                        a = -a;
                    }
                    for (; a > 0x3FFF; a -= 0x4000) {
                    }
                    if (a > 0x3000 || a < 0x1000) {
                        if (w->port_c != 0) {
                            snd_midi_stop(w->port_c);
                            w->port_c = -1;
                        }
                    } else if (w->port_c == -1) {
                        w->port_c = snd_midi_play(0, 0x109);
                    }
                } else {
                    w->limit_a = w->limit_b;
                    if (w->beam_time == 90) {
                        w->port_b = snd_midi_play(0, 0x108);
                        w->port_c = snd_midi_play(0, 0x109);
                    }
                    w->beam_time++;
                    if (w->beam_time == 0xB4) {
                        w->dir_a ^= 1;
                    }
                }
                if (w->timer > 0x80 && (w->timer & 3) == 0) {
                    if (w->dir_a != 0) {
                        if (w->limit_a > w->recoil[0]) {
                            w->recoil[0]++;
                        } else if (w->limit_a < w->recoil[0]) {
                            w->recoil[0]--;
                        }
                    } else {
                        if (-(Sint32)w->limit_a < w->recoil[0]) {
                            w->recoil[0]--;
                        } else if (w->recoil[0] < -(Sint32)w->limit_a) {
                            w->recoil[0]++;
                        }
                    }
                    if (w->dir_b != 0) {
                        if (w->limit_b > w->recoil[1]) {
                            w->recoil[1]++;
                        } else if (w->limit_b < w->recoil[1]) {
                            w->recoil[1]--;
                        }
                    } else {
                        if (-(Sint32)w->limit_b < w->recoil[1]) {
                            w->recoil[1]--;
                        } else if (w->recoil[1] < -(Sint32)w->limit_b) {
                            w->recoil[1]++;
                        }
                    }
                    if (w->dir_c != 0) {
                        if (w->limit_c > w->recoil[2]) {
                            w->recoil[2]++;
                        } else if (w->limit_c < w->recoil[2]) {
                            w->recoil[2]--;
                        }
                    } else {
                        if (-(Sint32)w->limit_c < w->recoil[2]) {
                            w->recoil[2]--;
                        } else if (w->recoil[2] < -(Sint32)w->limit_c) {
                            w->recoil[2]++;
                        }
                    }
                }
                if (w->timer > 0x100) {
                    alive = 0;
                    if (play_mode == 3) {
                        x = (ships_q[0]->pos[0] + ships_q[1]->pos[0]) * 0.5f;
                        y = (ships_q[0]->pos[1] + ships_q[1]->pos[1]) * 0.5f;
                        alive = (ships_q[0]->state == 2) & (ships_q[1]->state == 2);
                    } else if (play_mode == 2) {
                        x = ships_q[1]->pos[0];
                        y = ships_q[1]->pos[1];
                        alive = ships_q[1]->state == 2;
                    } else if (play_mode == 1) {
                        x = ships_q[0]->pos[0];
                        y = ships_q[0]->pos[1];
                        alive = ships_q[0]->state == 2;
                    } else {
                        y = 1.0f;
                        x = 1.0f;
                    }
                    if (x > 0.0f) {
                        if (w->drift_x > -0.025f) {
                            w->drift_x -= 0.001f;
                        }
                    } else {
                        if (w->drift_x < 0.025f) {
                            w->drift_x += 0.001f;
                        }
                    }
                    w->pos.x += w->drift_x;
                    if (w->pos.x < -5.0f) {
                        w->pos.x = -5.0f;
                        w->drift_x = 0.0f;
                    } else if (w->pos.x > 5.0f) {
                        w->pos.x = 5.0f;
                        w->drift_x = 0.0f;
                    }
                    if (alive) {
                        if (play_mode == 3) {
                            d0 = njSqrt(ships_q[0]->pos[0] * ships_q[0]->pos[0] + ships_q[0]->pos[1] * ships_q[0]->pos[1]);
                            d1 = njSqrt(ships_q[1]->pos[0] * ships_q[1]->pos[0] + ships_q[1]->pos[1] * ships_q[1]->pos[1]);
                            if (d0 > d1) {
                                x = ships_q[0]->pos[0];
                                y = ships_q[0]->pos[1];
                            } else {
                                x = ships_q[1]->pos[0];
                                y = ships_q[1]->pos[1];
                            }
                        }
                        w->dist = njSqrt(x * x + y * y);
                        if (w->dist > 36.0f) {
                            if (y > 0.0f) {
                                if (w->drift_y < 0.05f) {
                                    w->drift_y += 0.0025f;
                                }
                            } else {
                                if (w->drift_y > -0.05f) {
                                    w->drift_y -= 0.0025f;
                                }
                            }
                        } else {
                            w->pos.y *= 0.995f;
                            w->drift_y = 0.0f;
                        }
                        w->pos.y += w->drift_y;
                    } else {
                        w->pos.y *= 0.995f;
                        w->drift_y = 0.0f;
                    }
                }
                if (w->timer == 3000 && w->beams == -1) {
                    w->dir_a ^= 1;
                    w->dir_b ^= 1;
                    w->dir_c ^= 1;
                }
                w->timer++;
            }
        } else {
            w->flag_15 = 1;
            w->state = 7;
        }
        break;
    case 5:
        snd_midi_stop(w->port_d);
        snd_midi_stop(w->port_a);
        snd_midi_stop(w->port_b);
        if (w->port_c != -1) {
            snd_midi_stop(w->port_c);
        }
        stage_state_q.flags[6] |= 2;
        w->timer_end = 1;
        w->fade = 1;
        ((Uint8 *)ships_q[0])[1] |= 0x40;
        ((Uint8 *)ships_q[1])[1] |= 0x40;
        bonus_keep_set(1);
        w->beams = -128;
        w->go = 0;
        snd_midi_play(0, 0x105);
        w->timer = 0;
        w->state++;
        /* falls into state 6 */
    case 6:
        if (w->timer < 0x13B && (w->timer & 3) == 0) {
            a = rand16();
            f = rand_f();
            polar_point(((Float)((Sint32)w->timer / 75) + 1.0f) * (f * 2.5f + 4.0f), a, &pt);
            pt.x += w->pos.x;
            pt.y += w->pos.y;
            pt.z = w->pos.z + 7.5f;
            polar_point(((Float)((Sint32)w->timer / 100) + 1.0f) * 0.125f, a, &vel);
            vel.z = 0.75f;
            flags = 0x22;
            if ((w->timer & 4) != 0) {
                flags = 0x22 | 0x80;
            }
            f = rand_f();
            a = rand16();
            spin = (rand16() & 0x1FF) - 0x100;
            bullet_create(flags, &pt, &vel, a, spin, 0.0f, 0.95f,
                          ((Float)(0x168 - w->timer) * 0.0025f + 0.5f) * (f * 0.125f + 1.625f));
        }
        w->rot[0] -= 0x18;
        w->rot[2] += 0x10;
        rotor_settle(w);
        w->pos.x *= 0.995f;
        w->pos.y *= 0.995f;
        w->pos.z -= 0.225f;
        if (w->timer > 0x96) {
            if (w->sub_count < 0x10) {
                w->sub_count++;
            }
        } else if ((w->timer & 1) == 0) {
            a = rand16();
            f = rand_f();
            polar_point(f * 2.5f + 27.5f, a, &pt);
            pt.x += w->pos.x;
            pt.y += w->pos.y;
            pt.z = w->pos.z;
            vel.x = 0.0f;
            vel.y = 0.0f;
            vel.z = 0.5f;
            f = rand_f();
            a = rand16();
            spin = (rand16() & 0x1FF) - 0x100;
            bullet_create(0x22, &pt, &vel, a, spin, 0.0f, 0.95f,
                          ((Float)(0x168 - w->timer) * 0.0025f + 0.5f) * (f * 0.125f + 1.625f));
        }
        t = w->timer++;
        if (t == 0xB4) {
            boss_blast_create(w, &w->matrix, 1.5f);
        }
        break;
    case 7:
        stage_state_q.flags[6] |= 2;
        snd_midi_stop(w->port_b);
        if (w->port_c != -1) {
            snd_midi_stop(w->port_c);
        }
        w->beams = -128;
        w->drift_x = 0.0f;
        w->drift_y = 0.0f;
        w->drift_z = 0.0f;
        w->go = 0;
        w->state++;
        /* falls into state 8 */
    case 8:
        if (w->drift_z > -0.175f) {
            w->drift_z -= 0.005f;
            w->pos.z += w->drift_z;
        } else {
            if (w->drift_y > -1.0f) {
                w->drift_y -= 0.005f;
            }
            w->pos.z += w->drift_z;
            w->pos.y += w->drift_y;
            if (w->pos.y < -150.0f) {
                task_end(w);
                players_dec_26();
            }
        }
        rotor_settle(w);
        break;
    }
    w->port_d = snd_midi_playing(w->port_d, 0x10A);
    w->spin += w->recoil[0];
    w->blade_base += w->recoil[1];
    w->spin_b += w->recoil[2];
    a = w->spin;
    for (k = 0; k < 4; k++) {
        polar_point(6.25f, a, &w->hub_pt[k]);
        w->hub_pt[k].x += w->pos.x;
        w->hub_pt[k].y += w->pos.y;
        w->hub_pt[k].z = 0.0f;
        w->hub_ang[k] = a;
        a += 0x4000;
    }
}

