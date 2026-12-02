/* wheel_update.c: the boss wheel's update (wheel_update.h). */
#include "sdk.h"
#include "task.h"
#include "game.h"
#include "script.h"
#include "sound.h"
#include "result.h"
#include "bullet.h"
#include "ikmath.h"
#include "area.h"
#include "follow_fx.h"
#include "piece_fx.h"
#include "wheel_fire.h"
#include "wheel_fx.h"
#include "wheel_pellet.h"
#include "wheel_update.h"

extern Uint8 DAT_8c174e18;                          /* 8C174E18: the game's setting (0 to 2) */
extern Sint32 rand16(void);                         /* 8C079530 */
extern Sint32 __l_mods(Sint32 a, Sint32 b);         /* the compiler's signed remainder (8C078228) */
extern Float DAT_8c0f69a0[14];                      /* 8C0F69A0: the seven points an arm's area starts from */

/* what a node's pointers (at +0x4C, +0x60, +0x74, +0x88) point to has a word at +4 */
#define NODE_CLEAR(n, off) (*(Sint32 *)(*(Uint8 **)((Uint8 *)(n) + (off)) + 4) = 0)

/* 8C0BA398: the boss wheel's update. The state (+5): 0 waits for the stage's position (3836.66), then clears the core's flag
   0x27; 1 makes the hit object; 2 (every 32 frames an aimed shot, 24 in each of two rows) grows the arms' radii, the turn
   speed and the glow, and goes on at its 0x30th shot; 3 and 4 run the aimed shots and the state machine of the steps, with the
   radii by the core's angle, the pellet mode, and end when the core's angle passes 0x10000; 5 makes the boss timer and the
   watch; 6 spins up (sound, glow, sparks, pieces, the twelve orbs); 7 waits for the core's flag 0x25 or the life; 8 a burst and
   9 stops the sound; 10 stops the turn at its places; 11 turns home. Then the arms' fall (+0x180), the turn and angle, the arms'
   points, their areas, and the 16 points: every 6th (pellets, mode 1) or 11th (homing shots, mode 2) frame each fires */
void wheel_update(void *work)
{
    WheelWork *w = work;
    Uint8 i;
    Uint32 idx;
    Uint8 kind;
    Sint32 a, b, step;
    Sint32 turn;
    Uint8 c6;
    Sint32 c12;
    Float fr14, fr15;
    Float *p;
    NJS_POINT3 pos;
    NJS_POINT3 vel;
    NJS_POINT3 in;
    NJS_POINT3 q1;
    NJS_POINT3 q2;
    NJS_POINT3 q3;
    NJS_POINT3 q4;
    Float f;

    if (((Task *)w->core - 1)->dying != 0) {
        task_end(w);
        return;
    }
    for (i = 0; i < 16; i++) {
        if (w->shots[i] != 0 && ((Task *)w->shots[i] - 1)->dying != 0) {
            w->shots[i] = 0;
        }
    }
    switch (w->state) {
    case 0:
        if (stage_state_q.pos > 3836.6614f) {
            w->core->flag_27 = 0;
            w->state = w->state + 1;
        }
        break;
    case 1:
        w->hit_on = 1;
        w->boxes_on = 1;
        boss_hit_make((BossWheel *)w);
        w->rot[0] = 0;
        w->rot[1] = 0x12;
        w->count = 0;
        w->wait = 0;
        w->state = w->state + 1;
    case 2:
        if ((w->wait & 0x1F) == 0) {
            idx = (w->wait & 0x20) == 0;
            kind = w->rot[idx] >= 12;
            wheel_aim_make(idx == 0 ? 20.0f : 26.25f, kind, (ShotParent *)w, 0, idx == 0 ? 0x60 : -0x60,
                           (DAT_8c174e18 != 0 || (w->count & 2) != 0) ? 104 : -1);
            w->rot[idx] = w->rot[idx] + 1;
            if (w->rot[idx] == 24) {
                w->rot[idx] = 0;
            }
            w->count = w->count + 1;
        }
        if (w->angle_speed > -0x20) {
            w->angle_speed--;
        }
        for (i = 0; i < 5; i++) {
            if (w->rad[i] < 8.0f) {
                w->rad[i] = w->rad[i] + 0.025f;
            }
        }
        if (w->wait > 0x56) {
            a = w->angle;
            for (i = 0; i < 5; i++) {
                a = a & 0xFFFF;
                if (a < 0x3000 && a > 0x2600) {
                    if (w->rad[i] < 16.0f) {
                        w->rad[i] = w->rad[i] + 0.1f;
                        if (w->rad[i] > 16.0f) {
                            w->rad[i] = 16.0f;
                        }
                    }
                }
                if (a < 0xD000 && a > 0xC600) {
                    if (w->rad[i] > 8.0f) {
                        w->rad[i] = w->rad[i] - 0.1f;
                    }
                }
                a += 0x3333;
            }
        }
        if (w->wait > 0x1A0 && (w->wait & 1) == 0 && w->turn_speed < 0x40) {
            w->turn_speed++;
        }
        if (w->wait == 0x1C8) {
            w->mat_on = 1;
            wheel_glow_make((BossWheel *)w, 0x10A00, 0.5f);
        }
        if (w->wait == 0x222) {
            w->mode = 1;
        }
        if (w->count == 0x30) {
            w->state = w->state + 1;
        }
        break;
    case 3:
        w->wait = 0;
        w->rot[0] = 0;
        w->rot[1] = 0;
        w->count = 0;
        w->step_state = 0;
        w->glow_made = 0;
        w->core->state = w->core->state + 1;
        w->state = w->state + 1;
    case 4:
        boss_wheel_aim((BossWheel *)w);
        boss_wheel_steps((BossWheel *)w);
        if (w->core->angle > 0x7C00) {
            if (w->turn_speed > -0x40) {
                w->turn_speed--;
            }
            if ((w->wait & 7) == 0 && w->angle_speed < 0x20) {
                w->angle_speed++;
            }
        }
        if (w->core->angle < 0x6800 || w->core->angle > 0x9800) {
            for (i = 0; i < 5; i++) {
                if (w->rad[i] < 16.0f) {
                    w->rad[i] = w->rad[i] + 0.1f;
                    if (w->rad[i] > 16.0f) {
                        w->rad[i] = 16.0f;
                    }
                }
            }
        } else {
            for (i = 0; i < 5; i++) {
                if (w->rad[i] > 0.0f) {
                    w->rad[i] = w->rad[i] - 0.05f;
                }
            }
        }
        a = w->core->angle;
        if (a >= 0xF800) {
            w->mode = 0;
        } else if (a >= 0x8E00) {
            w->mode = 1;
        } else if (a >= 0x8A00) {
            if (w->glow_made == 0) {
                w->mat_on = 1;
                wheel_glow_make((BossWheel *)w, 0x10A00, 0.5f);
                w->glow_made = 1;
            }
        } else if (a >= 0x6600) {
            w->mode = 0;
        } else {
            w->mode = 1;
        }
        if (w->phase == 0 && w->core->angle >= 0xFA80) {
            w->phase = 1;
        }
        if (w->core->angle >= 0x10000) {
            w->core->angle = 0x10000;
            w->core->state = w->core->state + 1;
            w->state = w->state + 1;
        }
        break;
    case 5:
        boss_timer_create(w->core, &w->core->unk_24[0], &w->core->unk_24[1], 45);
        w->watch = wheel_watch_make((BossWheel *)w);
        w->life = 12;
        w->flag_3b0 = 0;
        w->scale = 2.5f;
        w->spark_rate = 0.0075f;
        w->speed_goal = DAT_8c174e18 == 0 ? 0x40 : 0x80;
        w->flag_0d = 0;
        w->wait = 0;
        w->state = w->state + 1;
        break;
    case 6:
        if (w->turn_speed < w->speed_goal) {
            w->turn_speed++;
        } else if (w->speed_goal < w->turn_speed) {
            w->turn_speed--;
        }
        if ((stage_state_q.flags[6] & 4) != 0 && w->speed_goal > 0x40) {
            w->speed_goal -= 0x20;
        }
        if (w->wait == 0x10) {
            snd_midi_play(0, 0x107);
            w->mat_on = 1;
            wheel_glow_make((BossWheel *)w, 0x10A02, 1.0f);
        }
        if (w->wait > 0x10 && w->wait < 0x80) {
            w->scale = w->scale + 0.04375f;
            if (w->spark_rate < 0.02f) {
                w->spark_rate = w->spark_rate + 0.000125f;
            }
            wheel_sparks((BossWheel *)w);
        }
        if (w->wait == 0x80) {
            wheel_pieces((BossWheel *)w);
            w->flag_3b0 = 1;
            w->mode = 2;
            w->sparks = 0;
            w->rate = 0.75f;
            w->port = snd_midi_play(0, 0x109);
        }
        if (w->wait == 0x100) {
            w->core->unk_24[0] = 1;
            w->wait = 0;
            a = (Uint16)rand16();
            for (i = 0; i < 12; i++) {
                wheel_orb_make((ShotParent *)w, (i & 1) == 0, a, i);
                a += 0x1555;
            }
            w->state = w->state + 1;
        }
        break;
    case 7:
        if (w->core->unk_24[1] == 0) {
            if (w->life == 0) {
                w->core->unk_24[1] = 1;
                w->state = 8;
            } else if (w->wait > 0x80 && (w->wait & 0x1F) == 0) {
                snd_shot_play(0, 0x106);
            }
        } else {
            w->flag_0d = 1;
            w->state = 9;
        }
        break;
    case 8:
        pos.x = w->pos.x;
        pos.y = w->pos.y;
        pos.z = 16.0f;
        vel.x = 0.0f;
        vel.y = 0.0f;
        vel.z = 0.0f;
        bullet_burst_b(&pos, &vel, 21, 1.5f, 1.5f);
        snd_shot_play(&pos, 0x10D);
        w->state = w->state + 1;
    case 9:
        snd_midi_stop(w->port);
        w->port = -1;
        w->mode = 0;
        w->flag_08 = 0;
        w->core->state = w->core->state + 1;
        w->state = w->state + 1;
    case 10:
        if (stage_state_q.pos > 3867.6614f) {
            w->hit_on = 0;
        }
        if (w->flag_08 == 0) {
            a = (Uint16)w->turn;
            if (a > 0x5800 && a < 0x6800) {
                w->flag_08 = 1;
            } else if (a > 0xD800 && a < 0xE800) {
                w->flag_08 = 1;
            }
        } else if (w->turn_speed > 0) {
            w->turn_speed--;
        } else if (w->hit_on == 0) {
            w->turn = (Uint16)w->turn;
            w->state = w->state + 1;
        }
        break;
    case 11:
        turn = w->turn;
        if (turn < 0x4000) {
            w->turn = turn - 0x10;
            if (w->turn < 0) {
                w->turn = 0;
            }
            return;
        }
        if (turn < 0x8000) {
            w->turn = turn + 0x10;
            if (w->turn > 0x8000) {
                w->turn = 0x8000;
            }
            return;
        }
        if (turn >= 0xC000) {
            w->turn = turn + 0x10;
            if (w->turn > 0x10000) {
                w->turn = 0x10000;
            }
            return;
        }
        w->turn = turn - 0x10;
        if (w->turn < 0x8000) {
            w->turn = 0x8000;
        }
        return;
    }
    switch (w->phase) {
    case 0:
        break;
    case 1:
        w->phase_t = 0;
        w->fall = 0.0f;
        w->boxes_on = 0;
        NODE_CLEAR(w->nodes[4], 0x88);
        NODE_CLEAR(w->nodes[4], 0x74);
        NODE_CLEAR(w->nodes[4], 0x60);
        NODE_CLEAR(w->nodes[4], 0x4C);
        NODE_CLEAR(w->nodes[0], 0x88);
        NODE_CLEAR(w->nodes[0], 0x74);
        NODE_CLEAR(w->nodes[0], 0x60);
        NODE_CLEAR(w->nodes[0], 0x4C);
        w->phase = w->phase + 1;
    case 2:
        for (i = 0; i < 5; i++) {
            w->fall = w->fall + 0.0005f;
            w->yoff[i] = w->yoff[i] - w->fall;
            w->rad[i] = w->fall + w->rad[i];
            w->ang[i] = w->ang[i] - 64.0f;
        }
        if (w->phase_t == 0) {
            w->lit[1] = 0;
            w->lit[2] = 0;
            w->lit[3] = 0;
        } else if (w->phase_t == 0x30) {
            boss_wheel_burst((BossWheel *)w, 4);
        } else if (w->phase_t == 0x60) {
            boss_wheel_burst((BossWheel *)w, 0);
            w->phase = w->phase + 1;
        }
        w->phase_t = w->phase_t + 1;
        break;
    }
    w->turn = w->turn + w->turn_speed;
    w->angle = w->angle + w->angle_speed;
    if (w->phase < 3) {
        njPushMatrixEx();
        njTranslateEx(&w->pos);
        njRotateZ(0, w->angle);
        for (i = 0; i < 5; i++) {
            in.x = 0.0f;
            in.y = -w->rad[i];
            in.z = 0.0f;
            njCalcPointEx(&in, &w->arm[i]);
            njRotateZ(0, 0x3333);
        }
        njPopMatrixEx();
    }
    if (w->boxes_on != 0) {
        for (i = 0; i < 5; i++) {
            area_rotate(&w->areas[i], DAT_8c0f69a0, w->angle + 0x3333 * i);
            area_add((Float *)&w->arm[i], &w->areas[i]);
        }
    }
    w->wait = w->wait + 1;
    if (w->mode == 0) {
        return;
    }
    if (w->mode == 1) {
        c6 = __l_mods(w->sparks, 6) == 0;
        c12 = __l_mods(w->sparks, 12) == 0;
        fr15 = 0.35f;
    } else if (w->mode == 2) {
        c6 = __l_mods(w->sparks, 11) == 0;
        kind = 0x19;
        fr15 = w->rate;
        fr14 = 1.225f;
    }
    if (c6 != 0) {
        a = w->turn + 0x800;
        b = 0x800 - w->turn;
        step = 0x1000;
        for (i = 0; i < 16; i++) {
            if ((i & 1) != 0) {
                if (w->mode == 1) {
                    polar_point(2.0f, a, &q1);
                    q1.x = w->pts[i].x + q1.x;
                    q1.y = w->pts[i].y + q1.y;
                    q1.z = w->pts[i].z;
                    wheel_pellet_make(w, 0x11, (Float *)&q1, a, fr15);
                    if (c12 != 0) {
                        piece_spawn(7, w, &w->pts[i], 0.25f, 20.0f);
                    }
                } else {
                    polar_point(3.0f, a, &q2);
                    q2.x = w->pts[i].x + q2.x;
                    q2.y = w->pts[i].y + q2.y;
                    q2.z = w->pts[i].z;
                    {
                        Homer *h = homer_create(fr15, fr14, (Sint32)w->watch, kind, 0x11, &q2, a, (Float *)w->shots[i]);

                        if (w->shots[i] != 0) {
                            w->shots[i]->unk_a8 = (Sint32)h;
                        }
                        w->shots[i] = h;
                    }
                    follow_create(3, 0x1870000, w, (Float *)&w->pts[i], 0, a);
                }
            }
            a += step;
            if ((i & 1) == 0) {
                if (w->mode == 1) {
                    polar_point(2.0f, b, &q3);
                    q3.x = w->pts[i].x + q3.x;
                    q3.y = w->pts[i].y + q3.y;
                    q3.z = w->pts[i].z;
                    p = wheel_pellet_make(w, 0x22, (Float *)&q3, b, fr15);
                    if (c12 != 0) {
                        piece_spawn(4, w, &w->pts[i], 0.25f, 20.0f);
                    }
                } else {
                    polar_point(3.0f, b, &q4);
                    q4.x = w->pts[i].x + q4.x;
                    q4.y = w->pts[i].y + q4.y;
                    q4.z = w->pts[i].z;
                    {
                        Homer *h = homer_create(fr15, fr14, (Sint32)w->watch, kind, 0x22, &q4, b, (Float *)w->shots[i]);

                        if (w->shots[i] != 0) {
                            w->shots[i]->unk_a8 = (Sint32)h;
                        }
                        w->shots[i] = h;
                        p = (Float *)h;
                    }
                    follow_create(3, 0x1840000, w, (Float *)&w->pts[i], 0, b);
                }
                if ((p[0] > 30.0f && p[4] < 0.0f) || (p[0] < -30.0f && p[4] > 0.0f) || (p[1] > 40.0f && p[5] < 0.0f)
                    || (p[1] < -40.0f && p[5] > 0.0f)) {
                    p[7] = 5.0f;
                }
            }
            b += step;
        }
    }
    w->sparks = w->sparks + 1;
}
