/* boss_side_update.c: the update of a boss side (task made by boss_side_make). While its state is 0 the side can be
   shot apart: each hit object that has no hit points left (hit_a first, then hit_b) bursts (kill_fx_b), loses its
   part of the model and is marked dead; when both are dead and the level is 0 the state goes to 1; 0x3C frames
   later a burst, the fork control and a sound, and state 2 (over). Every 0x50 frames a wide shot (or, when the
   fight is over, the end: players_dec_26 and task_end). Its moves (phase 0 to 4) rise, drop, wait and turn it;
   the swing (sub) spins the model; the gun point is the place turned by the aim; from phase 3 it fires wisps,
   pieces and shot pairs; and the aim turns towards the ship while the motion plays. */
#include "sdk.h"
#include "task.h"
#include "collide.h"
#include "model.h"
#include "stage_bar.h"
#include "boss_side_update.h"

extern Uint8 DAT_8c174e18;                              /* 8C174E18: the setting (0 to 2) */
extern Uint8 DAT_8c1e7d50;                              /* 8C1E7D50: stage_state_q + 0x2C: bit 2: the boss is hurt */
extern Uint16 DAT_8c0ee6f8[3];                          /* 8C0EE6F8: the swing's spin to, by the setting */
extern Float DAT_8c0ee700[3];                           /* 8C0EE700: the point the gun is at */
extern Uint8 DAT_8c0ee70c[5];                           /* 8C0EE70C: the frames between shots, by the level */
extern void *ships_q[2];                                /* 8C1E7E88: the ships' work */

extern void snd_shot_play(NJS_POINT3 *pos, Uint16 id);
extern void snd_midi_play(NJS_POINT3 *pos, Uint16 id);
extern void bullet_burst_b(NJS_POINT3 *pos, NJS_POINT3 *vel, Uint8 count, Float a, Float size);
extern void kill_fx_b(Uint32 unused, Uint8 *obj, NJS_POINT3 *pos, NJS_POINT3 *vel, Float speed, Uint32 n);
extern void fork_ctl_make(void);
extern void players_dec_26(void);
extern void task_end(void *work);
extern void wide_shot_fire(Sint32 kind, Float a);
extern void satellite_make(void *parent, Uint8 motion, Uint8 side);
extern Sint32 rand16(void);
extern Sint32 aim_player_index(Float *pos);
extern void shot_pair_fire(Sint32 kind, Float *vec, Float a, Float b);
extern void wisp_aim_a(Float speed, Uint32 p2, NJS_POINT3 *pos, Sint32 ang);
extern void piece_spawn(Uint8 flags, void *parent, NJS_POINT3 *pos, Float speed, Float size);
extern Sint32 aim_angle(Uint32 which, Float *pos);
extern Sint32 angle_diff(Uint32 a, Uint16 b);
extern Sint32 motion_step(Uint32 flags, Uint32 id, Uint32 n, Float *frame, Float step);

/* 8C0AC834: a boss side's update (task update, work 0xFC) */
void boss_side_update(void *work)
{
    SideWork *w = work;
    NJS_POINT3 pos;
    NJS_POINT3 vel;
    NJS_POINT3 pos2;
    NJS_POINT3 vel2;
    Float vec[3];
    Float kick[3];
    NJS_POINT3 at;
    Uint16 swings[3];
    Uint8 shots[5];

    if (w->state == 0) {
        if (w->dead_a == 0) {
            stage_bar_set(&w->hit_a);
            if (w->hit_a.hp == 0) {
                pos.x = w->pos.x + 5.0f;
                pos.y = w->pos.y;
                pos.z = w->pos.z + 5.0f;
                vel.x = 0.0f;
                vel.y = -0.5f;
                vel.z = 0.0f;
                w->nodes[7].object->model = 0;
                kill_fx_b(0, (Uint8 *)&w->hit_a, &pos, &vel, 0.75f, 25);
                w->hit_a.flag = 0;
                snd_shot_play(&pos, 13);
                w->dead_a = 1;
                w->wait = 0x3C;
            }
        }
        if (w->dead_b == 0) {
            stage_bar_set(&w->hit_b);
            if (w->hit_b.hp == 0) {
                w->nodes[8].object->model = 0;
                pos2.x = w->pos.x - 5.0f;
                pos2.y = w->pos.y;
                pos2.z = w->pos.z + 5.0f;
                vel2.x = 0.0f;
                vel2.y = -0.5f;
                vel2.z = 0.0f;
                kill_fx_b(0, (Uint8 *)&w->hit_b, &pos2, &vel2, 0.75f, 25);
                w->hit_b.flag = 0;
                snd_shot_play(&pos2, 13);
                w->dead_b = 1;
                w->wait = 0x3C;
            }
        }
        if (w->dead_a != 0 && w->dead_b != 0 && w->level == 0) {
            w->state = 1;
            w->delay = 0;
        }
    } else if (w->state == 1) {
        Uint8 d = w->delay;

        w->delay = d + 1;
        if (d == 0x3C) {
            vec[0] = 0.0f;
            vec[1] = -1.0f;
            vec[2] = 0.0f;
            bullet_burst_b(&w->pos, (NJS_POINT3 *)vec, 16, 1.25f, 1.25f);
            fork_ctl_make();
            snd_midi_play(&w->pos, 0x104);
            w->state++;
        }
    }
    if (w->tick == 0) {
        if (w->ending != 0) {
            players_dec_26();
            task_end(w);
            return;
        }
        wide_shot_fire(2, 80.0f);
        w->rounds++;
    }
    w->tick++;
    if (w->tick == 0x50) {
        w->tick = 0;
    }
    switch (w->phase) {
    case 0:
        w->step = 0;
        w->shot_n = 0;
        w->sub = 0;
        w->time = 0;
        w->vel[0] = 0.0f;
        w->vel[1] = 0.0f;
        w->vel[2] = 0.0f;
        swings[0] = DAT_8c0ee6f8[0];
        swings[1] = DAT_8c0ee6f8[1];
        swings[2] = DAT_8c0ee6f8[2];
        w->spin_to = swings[DAT_8c174e18];
        w->phase++;
        /* fall through */
    case 1:
        if (w->time > 0x395) {
            Float ship_x;

            if (w->time < 0x571) {
                ship_x = *(Float *)((Uint8 *)ships_q[(Uint8)aim_player_index(&w->pos.x)] + 0x60);
            } else {
                ship_x = 0.0f;
            }
            if (w->pos.x > ship_x) {
                w->vel[0] = -0.1f;
            } else {
                w->vel[0] = 0.1f;
            }
            w->vel[0] = w->vel[0] * 0.95f;
            w->pos.x = w->pos.x + w->vel[0];
            if (w->vel[1] < 0.175f) {
                w->vel[1] = w->vel[1] + 0.05f;
                if (w->vel[1] > 0.175f) {
                    w->vel[1] = 0.175f;
                }
            }
            if (w->landed != 0) {
                Float limit;

                if (w->time < 0x4A8) {
                    limit = -37.5f;
                } else {
                    limit = -32.5f;
                }
                if (w->pos.y > limit) {
                    if (w->vel[1] > 0.0f) {
                        w->vel[1] = w->vel[1] - 0.725f;
                    }
                }
                w->landed = 0;
            }
            w->pos.y = w->pos.y + w->vel[1];
            if (w->time == 0x61F) {
                w->pos.x = 0.0f;
                w->fall = w->vel[1];
                w->to = 22.5f;
                w->curve = 0;
                w->phase++;
                snd_midi_play(0, 0x102);
            }
        }
        w->time++;
        break;
    case 2:
        if (w->curve < 0x8000) {
            Float f;

            w->fall = w->fall - 0.025f;
            w->pos.y = w->pos.y + w->fall;
            w->from = w->pos.y;
            w->curve = w->curve + 0x60;
            f = njCos(w->curve);
            f = f * 0.5f + 0.5f;
            w->pos.y = f * w->from + w->to * (1.0f - f);
        } else if (w->tick == 0) {
            w->motion = 1;
            w->unk_58 = 0;
            w->frame = 0.0f;
            satellite_make(w, 0, 0);
            satellite_make(w, 1, 1);
            satellite_make(w, 2, 0);
            satellite_make(w, 3, 1);
            snd_midi_play(0, 0x101);
            w->unk_02 = 0;
            w->flip = rand16() & 1;
            w->time = 0;
            w->step++;
            w->curve = 0x8000;
            w->from = w->pos.x;
            w->to = w->pos.x;
            w->phase = 4;
            w->sub = 1;
            if (DAT_8c174e18 == 0) {
                w->wait = 0x1C2;
            } else if (DAT_8c174e18 == 1) {
                w->wait = 0x12C;
            } else if (DAT_8c174e18 == 2) {
                w->wait = 0x3C;
            }
        }
        break;
    case 3:
        w->time++;
        if (w->time >= 0x57) {
            w->curve = 0;
            w->step++;
            if (w->step == 0x10) {
                if (w->state == 0) {
                    snd_midi_play(&w->pos, 0x102);
                }
                w->hit_a.kind |= 0x82;
                w->hit_b.kind |= 0x82;
                w->from = w->pos.y;
                w->to = w->pos.y;
                if (w->state == 0) {
                    w->to = 150.0f;
                }
            } else {
                w->from = w->pos.x;
                w->to = w->pos.x;
                if (w->state == 0 && w->step > 2) {
                    Sint32 d;

                    if ((rand16() & 1) == 0) {
                        d = 10;
                    } else {
                        d = -10;
                    }
                    w->to = w->to + (Float)d;
                    if (w->to < 10.0f) {
                        if (w->to <= -10.0f) {
                            w->to = w->to + 20.0f;
                        }
                    } else {
                        w->to = w->to - 20.0f;
                    }
                }
            }
            w->phase++;
        }
        break;
    case 4:
        if (w->curve < 0x8000) {
            if (w->step == 0x10) {
                Float f;

                w->curve = w->curve + 0x200;
                f = njCos(w->curve >> 1);
                w->pos.y = f * w->from + w->to * (1.0f - f);
            } else {
                Float f;

                w->curve = w->curve + 0x200;
                f = njCos(w->curve);
                f = f * 0.5f + 0.5f;
                w->pos.x = f * w->from + w->to * (1.0f - f);
            }
        } else {
            kick[0] = 0.0f;
            kick[1] = 40.0f;
            kick[2] = 0.0f;
            if (w->step == 0x10) {
                w->phase = 5;
                w->ending = 1;
            } else {
                if (w->state == 0 && w->step > 1) {
                    Sint32 kind = 1;

                    if (w->pos.x == 0.0f) {
                        kind = 3;
                    } else if (w->pos.x > 0.0f) {
                        kind = 2;
                    }
                    shot_pair_fire(kind, kick, w->pos.x - 15.0f, w->pos.x + 15.0f);
                }
                w->time = 0;
                w->flip = rand16() & 1;
                w->unk_02 = 0;
                w->phase = 3;
            }
        }
        break;
    }
    if (w->sub != 0) {
        if (w->sub == 1) {
            if (w->swing < 0x4000) {
                w->swing = w->swing + 0x200;
                w->lift = njSin(w->swing) * 25.0f;
            } else {
                w->lift = 25.0f;
                w->swing = 0;
                w->glow = 1;
                w->sub++;
            }
        } else if (w->sub == 2) {
            if (w->motion_done != 0) {
                w->motion = 2;
                w->unk_58 = 1;
                w->frame = 0.0f;
                w->hit_a.kind &= 0xFF7D;
                w->hit_b.kind &= 0xFF7D;
            }
            if (w->step >= 0x10) {
                w->glow = 0;
            }
            if (w->swing < 0x4000) {
                w->swing = w->swing + 0x80;
                if (w->swing >= 0x4000) {
                    w->swing = 0x4000;
                }
                w->lift = 25.0f - njSin(w->swing) * 12.5f;
            }
            if ((DAT_8c1e7d50 & 4) != 0) {
                w->spin_to = w->spin_to - 0x20;
                if (w->spin_to < 0x60) {
                    w->spin_to = 0x60;
                }
            }
            if (w->spin_rate < w->spin_to) {
                w->spin_rate = w->spin_rate + 1;
            } else if (w->spin_to < w->spin_rate) {
                w->spin_rate = w->spin_rate - 1;
            }
            w->spin = w->spin + w->spin_rate;
        }
    }
    njPushMatrixEx();
    at.x = DAT_8c0ee700[0];
    at.y = DAT_8c0ee700[1];
    at.z = DAT_8c0ee700[2];
    njTranslate(0, w->pos.x, w->pos.y, 0.0f);
    njRotateZ(0, w->aim);
    njCalcPointEx(&at, &w->gun);
    njPopMatrixEx();
    if (w->state == 0 && w->step < 0x10 && w->phase >= 3) {
        shots[0] = DAT_8c0ee70c[0];
        shots[1] = DAT_8c0ee70c[1];
        shots[2] = DAT_8c0ee70c[2];
        shots[3] = DAT_8c0ee70c[3];
        shots[4] = DAT_8c0ee70c[4];
        if (w->wait == 0) {
            Float speed = 0.75f - (Float)w->level * 0.1f;

            if (w->shot_n < shots[w->level]) {
                w->shot_n++;
            } else {
                if (w->level < 3 || w->shot_k == 0 || w->shot_k == 3) {
                    Sint32 ang = aim_angle(2, &w->pos.x);

                    wisp_aim_a(speed, w->shot_k < 3 ? 0x11 : 0x22, &w->gun, ang);
                    piece_spawn(w->shot_k < 3 ? 4 : 7, w, &w->gun, 0.5f, 10.0f);
                }
                w->shot_k++;
                if (w->shot_k >= 6) {
                    w->shot_k = 0;
                }
                w->shot_n = 0;
            }
        } else {
            w->wait--;
            if (w->wait == 0) {
                w->shot_n = shots[w->level];
                w->shot_k = 0;
            }
        }
    }
    if (w->state < 2) {
        Sint32 d = angle_diff(w->aim, aim_angle(2, &w->pos.x));

        if (d > 0) {
            if (w->turn_rate > -0xC0) {
                w->turn_rate = w->turn_rate - 6;
            }
        } else if (w->turn_rate < 0xC0) {
            w->turn_rate = w->turn_rate + 6;
        }
        w->aim = w->aim + w->turn_rate;
        w->motion_done = motion_step(w->unk_58, 0x30000, w->motion, &w->frame, 0.5f);
    }
}
