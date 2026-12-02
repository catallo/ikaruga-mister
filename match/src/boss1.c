/* boss1.c: the first stage's boss. One task on list 3 (boss1_update, draw boss1_draw, work 0x2D0): a body drawn as
   a model with nodes (motion_step's frame), a left and a right arm shot (boss1_arms makes two of 8C09C2A4's
   tasks), a core with its own hit part, and three hit objects. boss1_update is a 0x1B-state machine: it comes in
   and stops, folds, sweeps its aim (boss1_sweep) and fires bolts (bolt_aim_b), spins its sprites (spin_create),
   is hurt (boss1_hurt) and at the end falls with a boss blast. boss1_phase is a second, smaller machine for the
   state that runs it. */
#include "sdk.h"
#include "task.h"
#include "ikmath.h"
#include "model.h"
#include "obj_draw.h"
#include "object.h"
#include "collide.h"
#include "sound.h"
#include "sprite.h"
#include "spin_fx.h"
#include "bullet.h"
#include "bolt.h"
#include "aim.h"
#include "tween.h"
#include "motion.h"
#include "game.h"
#include "player_update.h"
#include "script.h"
#include "result.h"
#include "wave_fx.h"
#include "boss_blast.h"
#include "tumbler.h"
#include "boss1.h"
#include "stage_bar.h"
#include "follow_fx.h"

extern void players_dec_26(void);
extern Uint32 rand16(void);                         /* 8C079530 */
extern Float rand_f(void);                          /* 8C07954C: -1 to 1 */
extern Uint8 DAT_8c174e18;                          /* 8C174E18: the difficulty (0 normal, 1 and 2 hard) */
extern Sint32 DAT_8c1e7e54;                         /* 8C1E7E54: the stage's fade colour */
extern void FUN_8c09c55c(Uint8 *flag, NJS_POINT3 *pos, NJS_POINT3 *dir, Uint8 side);   /* 8C09C55C: makes an arm shot */
extern void FUN_8c09d374(Float scale, Uint8 kind, Float *pos, Sint32 ang);                          /* 8C09D374 */
extern Float DAT_8c0e6e34[3];                       /* 8C0E6E34: (0, 11, 0) */
extern Float DAT_8c0e6e40[3];                       /* 8C0E6E40: (0, 2.25, 0) */
extern Float DAT_8c0e6e4c[3];                       /* 8C0E6E4C: the left arm shot's direction */
extern Float DAT_8c0e6e58[3];                       /* 8C0E6E58: the right arm shot's direction */
extern HitPart DAT_8c0e6f2c[];                      /* 8C0E6F2C: the body's first hit parts */
extern HitPart DAT_8c0e6f94[];                      /* 8C0E6F94: the body's second hit parts */
extern HitPart DAT_8c0e700c[];                      /* 8C0E700C: the arm's first hit parts */
extern HitPart DAT_8c0e7084[];                      /* 8C0E7084: the arm's second hit parts */
extern HitPart DAT_8c0e70ac[];                      /* 8C0E70AC: the core's first hit parts */
extern HitPart DAT_8c0e70b4[];                      /* 8C0E70B4: the core's second hit parts */
extern Float DAT_8c0e6ed0[3];                       /* 8C0E6ED0: (0, 7, 20): where the wave goes off */

/* 8C0998E4: draws the core: the matrix at +0x208, the part's model with its motion; the core is shot at until it
   is hit (the part's hit flag: then it is gone), and put in the hit list */
void boss1_draw_core(Boss1 *b)
{
    Uint8 done;

    if (b->unk_fe != 0) {
        njPushMatrixEx();
        njSetMatrix(0, &b->m_core);
        done = obj_model_draw_motion(b->frame2, 0x8010001, 0x30003, (DrawObj *)&b->hit_core, 0);
        njPopMatrixEx();
        if (b->unk_ff == 0 && done != 0) {
            b->unk_fe = 0;
        }
        if (b->unk_fd != 0) {
            hit_list_add(3, &b->hit_core);
        }
    }
}

/* 8C099994: the boss's draw: the body with its nodes and motion, the arm part when it is out, the three glows */
void boss1_draw(void *work)
{
    Boss1 *b = work;
    NJS_POINT2 s;
    Uint32 fl;

    njPushMatrixEx();
    njTranslate(0, b->pos[0], b->pos[1], b->pos[2] - (Float)DAT_8c1e7e90->dist);
    if (b->unk_ac != 0) {
        njPushMatrixEx();
        njRotateX(0, 0x4000);
        njRotateY(0, b->rot[1]);
        hit_list_add(3, &b->hit_arm);
        njPopMatrixEx();
    }
    njRotateX(0, b->rot[0]);
    njRotateY(0, b->rot[1]);
    njRotateZ(0, b->rot[2]);
    njGetMatrix(&b->m_body);
    njPushMatrixEx();
    obj_model_draw_nodes_motion(b->frame, 1, 0x30000, (DrawObj *)&b->hit_body, b->nodes, b, b->motion);
    boss1_draw_arm(b);
    boss1_draw_core(b);
    njPopMatrixEx();
    njPopMatrixEx();
    if (b->glow_alpha != 0) {
        njPushMatrixEx();
        njTranslate(0, b->point[0], b->point[1], b->point[2] - (Float)DAT_8c1e7e90->dist);
        s.x = s.y = b->glow_scale * (rand_f() * 0.05f + 1.0f);
        ((Uint8 *)&draw_color_a)[3] = b->glow_alpha;
        sprite_draw_here_z(1.0004f, 0x21840000, b->glow_id, &s, 0);
        if (b->glow_c > 0.0f) {
            s.x = s.y = b->glow_c * (rand_f() * 0.05f + 1.0f);
            sprite_draw_here_z(1.0004f, 0x21840000, 0x10800, &s, 0);
        }
        njPopMatrixEx();
    }
    if (b->flash != 0) {
        njPushMatrixEx();
        njTranslate(0, b->aim[0], b->aim[1], b->aim[2] - (Float)DAT_8c1e7e90->dist);
        fl = 0x21000002;
        if (b->flash_kind != 0) {
            fl |= 0x840000;
        } else {
            fl |= 0x870000;
        }
        s.x = s.y = b->flash_scale * (rand_f() * 0.05f + 1.0f);
        ((Uint8 *)&draw_color_a)[3] = b->flash;
        sprite_draw_here_z(1.0004f, fl, 0x10A02, &s, 0);
        s.x = s.y = b->flash_scale * (rand_f() * 0.05f + 1.0f);
        ((Uint8 *)&draw_color_a)[3] = b->flash >> 1;
        sprite_draw_here_z(1.0004f, fl, 0x10800, &s, 0);
        njPopMatrixEx();
    }
    if (b->flash2 > 0.0f) {
        njPushMatrixEx();
        njTranslate(0, b->aim[0], b->aim[1], b->aim[2] - (Float)DAT_8c1e7e90->dist);
        fl = 0x1000002;
        if (b->flash_kind2 != 0) {
            fl |= 0x840000;
        } else {
            fl |= 0x870000;
        }
        s.x = s.y = b->flash2 * (rand_f() * 0.05f + 1.0f);
        sprite_draw_here_z(1.0004f, fl, 0x10900, &s, 0);
        njPopMatrixEx();
    }
}

/* 8C099DC0: turns the point (0, 11, 0) by the boss's z angle at its place into +0x48 (the aim), then grows it away
   from the middle (x by 1.05 or 1.1 by its sign, y by 1.15) */
void boss1_sweep(Boss1 *b)
{
    njPushMatrixEx();
    njTranslate(0, b->pos[0], b->pos[1], 0.0f);
    njRotateZ(0, b->rot[1]);
    njCalcPointEx((NJS_POINT3 *)DAT_8c0e6e34, (NJS_POINT3 *)b->aim);
    njPopMatrixEx();
    if (b->aim[0] > 0.0f) {
        b->aim[0] = b->aim[0] * 1.05f;
        b->aim[1] = b->aim[1] * 1.15f;
    } else {
        b->aim[0] = b->aim[0] * 1.1f;
        b->aim[1] = b->aim[1] * 1.15f;
    }
}

/* 8C099E5C: turns the point (0, 2.25, 0) by the boss's angle into +0x108, shrinks its y, and puts the wave's place
   (+0x114) at three quarters and 0.575 of the boss's, 20 deep */
void boss1_point(Boss1 *b)
{
    njPushMatrixEx();
    njTranslate(0, b->pos[0], b->pos[1], 0.0f);
    njRotateZ(0, b->rot[1]);
    njCalcPointEx((NJS_POINT3 *)DAT_8c0e6e40, (NJS_POINT3 *)b->point);
    njPopMatrixEx();
    b->point[1] = b->point[1] * 0.975f;
    b->wave[0] = b->pos[0] * 0.75f;
    b->wave[1] = b->pos[1] * 0.575f;
    b->wave[2] = 20.0f;
}

/* 8C099F20: the boss's sway: its angle goes on by its step; x swings 12.5, y 20 plus a double swing, its z angle
   leans 3072 of the swing off 0x8000 */
void boss1_wobble(Boss1 *b)
{
    b->angle += b->angle_step;
    b->pos[0] = njSin(b->angle) * 12.5f;
    b->pos[1] = njSin(b->angle << 1) * 0.75f + 20.0f;
    b->rot[1] = (Sint32)(32768.0f - njSin(b->angle) * 3072.0f);
}

/* 8C099FB4: clears the arm flags and makes the two arm shots (the left with side a, the right with c) from a place
   2.5 above the boss's, then its fire counters and a sound */
void boss1_arms(Boss1 *b, Uint8 a, Uint8 c)
{
    NJS_POINT3 pos;
    NJS_POINT3 left;
    NJS_POINT3 right;

    left.x = DAT_8c0e6e4c[0];
    left.y = DAT_8c0e6e4c[1];
    left.z = DAT_8c0e6e4c[2];
    right.x = DAT_8c0e6e58[0];
    right.y = DAT_8c0e6e58[1];
    right.z = DAT_8c0e6e58[2];
    b->arm_a = 0;
    b->arm_b = 0;
    pos.x = b->pos[0];
    pos.y = b->pos[1] + 2.5f;
    pos.z = b->pos[2];
    FUN_8c09c55c(&b->arm_a, &pos, &left, a);
    FUN_8c09c55c(&b->arm_b, &pos, &right, c);
    b->fire_time = 0;
    b->fire_gap = 0;
    b->fire_count = 0;
    snd_shot_play(0, 0x104);
}

/* 8C09A074: a spinning sprite burst (spin_create) at the boss, two random angles; with flag, the player flag 2 */
void boss1_spin_a(Boss1 *b, Uint8 flag)
{
    Sint32 fl = 0;
    Uint32 r1;
    Uint32 r2;

    if (flag != 0) {
        fl |= 2;
    }
    r1 = rand16();
    r2 = rand16();
    spin_create(fl, b->glow_a, b->glow_b, 0.025f, b, &b->spin_stop, b->m_288, r1 & 0x7FFF, r2);
}

/* 8C09A0F4: the boss is hurt: a burst of bullets from just below it, a sound, the stage's flag 2 set; the body goes
   to its hurt motion */
void boss1_hurt(Boss1 *b)
{
    NJS_POINT3 pos;
    NJS_POINT3 vel;

    pos.x = b->pos[0] - 2.0f;
    pos.y = b->pos[1] - 10.0f;
    pos.z = 15.0f;
    vel.x = -0.25f;
    vel.y = -0.5f;
    vel.z = 0.0f;
    bullet_burst_a(&pos, &vel);
    snd_shot_play((NJS_POINT3 *)b->pos, 0x108);
    ((Uint8 *)&stage_state_q)[0x2C] |= 2;
    b->unk_ad = 0;
    b->motion = 11;
    b->motion_flags = 0;
    b->frame = 0.0f;
    b->step = 0.5f;
}

/* 8C09A1BC: the second state machine (run by state 0x14 of boss1_update), by the substate at +0x0D (14 of them;
   0 goes on into 1): the body stops and goes to its pose (0-2), then rains arm-shot volleys (3: at frame 0x40 four
   or five shots with their gaps by chance, until its motion ends), a wait (4), the pose (5, 6), the glow and the
   spins (7, 8, four times: 9, 10 end them), the hurt (0xB, 0xC, 0xD). It returns 1 when the boss's seconds have
   run out (the stage's timer), else 0 */
Uint32 boss1_phase(Boss1 *b)
{
    Uint8 kind;
    Uint8 vol;
    Uint8 miss;
    Uint8 gap;
    Uint8 pick;
    Uint8 n;
    Uint8 i;
    Uint16 v;
    Uint32 secs;
    NJS_POINT3 a;
    NJS_POINT3 to;

    if (b->unk_ad != 0 && b->hit_arm.hp == 0) {
        b->sub = 0xB;
    }
    switch (b->sub) {
    case 0:
        b->count_a = 0;
        b->sub++;
        /* fall through */
    case 1:
        if (b->frame == 0.0f) {
            b->hit_body.kind &= 0xFF7D;
            b->sub++;
        }
        break;
    case 2:
        b->motion = 10;
        b->step = 0.45f;
        b->motion_flags = 0;
        b->frame = 0.0f;
        b->timer = 0;
        b->sub++;
        break;
    case 3:
        if (b->timer == 0x40) {
            a.x = 4.5f;
            a.y = 7.8f;
            a.z = 11.5f;
            to.z = 0.0f;
            vol = b->count_a & 1;
            rand16();
            rand16();
            miss = rand16() & 3;
            gap = (Uint8)(miss + (Sint8)(rand16() % 3) + 1) % 4;
            pick = rand16();
            n = DAT_8c174e18 == 2 ? 5 : 4;
            for (i = 0; i < n; i++) {
                Float p4[12] = {22.0f, 10.0f, 0.0f, 7.5f, 8.5f, 0.0f, -7.5f, 8.5f, 0.0f, -22.0f, 10.0f, 0.0f};
                Float p5[15] = {22.0f, 8.5f, 0.0f, 11.0f, 2.5f, 0.0f, 0.0f, 8.5f, 0.0f, -11.0f, 2.5f, 0.0f,
                                -22.0f, 8.5f, 0.0f};

                if (DAT_8c174e18 != 0 || i != (Uint8)((pick & 1) + 1)) {
                    if (i == miss || i == gap) {
                        v = rand16() % 3;
                    } else {
                        v = rand16() % 3 + 3;
                    }
                    if (DAT_8c174e18 == 2) {
                        to.x = rand_f() * 2.5f + p5[i * 3];
                        to.y = p5[i * 3 + 1];
                        to.z = p5[i * 3 + 2];
                    } else {
                        to.x = rand_f() * 2.5f + p4[i * 3];
                        to.y = p4[i * 3 + 1];
                        to.z = p4[i * 3 + 2];
                    }
                    tumbler_create(&a, &to, 0x80 - v * 10, vol, v * 12 + 0xA0);
                }
            }
            b->count_a++;
            snd_shot_play(0, 0x106);
        }
        if (b->motion_done != 0) {
            secs = DAT_8c200de8 >> 16;
            if (b->count_a == 4 && (b->count_a = 0, secs > 10)) {
                b->motion = 0;
                b->step = 1.0f;
                b->motion_flags = 0;
                b->frame = 0.0f;
                b->timer = 0;
                b->sub++;
            } else {
                if (secs < 3) {
                    return 1;
                }
                b->count_b = 0;
                b->sub = 2;
            }
        }
        break;
    case 4:
        if (b->motion_done != 0) {
            b->sub++;
        }
        break;
    case 5:
        b->motion = 1;
        b->step = 0.5f;
        b->motion_flags = 0;
        b->frame = 0.0f;
        b->timer = 0;
        if (b->unk_ad != 0) {
            snd_midi_play(0, 0x102);
        }
        b->sub++;
        break;
    case 6:
        if (b->unk_ad != 0 && b->frame == 17.5f) {
            snd_midi_play(0, 0x103);
        }
        if (b->motion_done != 0) {
            b->unk_ac = 1;
            b->sub++;
        }
        break;
    case 7:
        b->timer = 0;
        b->glow_a = 2.5f;
        b->glow_b = 0.0075f;
        b->spin_stop = 0;
        boss1_sweep(b);
        b->flash = 0;
        b->flash_scale = 0.5f;
        b->flash_kind = 0;
        b->snd_b = snd_midi_play((NJS_POINT3 *)b->pos, 0x10E);
        b->sub++;
        break;
    case 8:
        kind = b->flash_kind;
        if (b->timer < 0x4C) {
            if (b->glow_a < 7.5f) {
                b->glow_a += 0.035f;
            }
            if (b->glow_b < 0.02f) {
                b->glow_b += 0.000125f;
            }
            if (b->flash != 0xFF) {
                b->flash += 5;
            }
            b->flash_scale += 0.025f;
            boss1_spin_a(b, kind);
        } else {
            if (DAT_8c174e18 == 0) {
                FUN_8c09d374(1.0f, kind, b->aim, 0x5000);
                if ((b->count_b & 1) == 0) {
                    FUN_8c09d374(1.0f, kind, b->aim, 0x9000);
                } else {
                    FUN_8c09d374(1.0f, kind, b->aim, 0x7000);
                }
                FUN_8c09d374(1.0f, kind, b->aim, 0xB000);
            } else {
                FUN_8c09d374(1.0f, kind, b->aim, 0x4C00);
                FUN_8c09d374(1.0f, kind, b->aim, 0x6600);
                FUN_8c09d374(1.0f, kind, b->aim, 0x8000);
                FUN_8c09d374(1.0f, kind, b->aim, 0x9A00);
                FUN_8c09d374(1.0f, kind, b->aim, 0xB400);
            }
            b->count_b++;
            snd_shot_play(0, 0x105);
            b->spin_stop = 1;
            wave_spawn(kind == 0 ? 7 : 4, DAT_8c0e6ed0, 0, 31, 1.0f, 1.0f, 4.0f);
            b->flash_kind2 = b->flash_kind;
            b->flash2 = 7.5f;
            if (b->count_b == 4) {
                b->timer = 0;
                b->flash = 0;
                b->sub++;
            } else {
                b->sub = 7;
            }
        }
        break;
    case 9:
        b->unk_ac = 0;
        snd_midi_play(0, 0x104);
        b->motion = 3;
        b->step = 0.5f;
        b->motion_flags = 0;
        b->frame = 0.0f;
        b->sub++;
        break;
    case 10:
        if (b->motion_done != 0) {
            secs = DAT_8c200de8 >> 16;
            if (secs < 3) {
                return 1;
            }
            b->sub = 2;
        }
        break;
    case 0xB:
        snd_midi_stop(b->snd_b);
        b->snd_b = -1;
        boss1_hurt(b);
        b->spin_stop = 1;
        b->flash = 0;
        b->sub++;
        break;
    case 0xC:
        if (b->motion_done != 0) {
            b->motion = 0;
            b->motion_flags = 0;
            b->frame = 0.0f;
            b->step = 1.0f;
            b->sub++;
        }
        break;
    case 0xD:
        if (b->motion_done != 0) {
            b->sub = 2;
        }
        break;
    }
    b->timer++;
    if (b->flash2 > 0.0f) {
        b->flash2 -= 0.5f;
    }
    b->snd_b = snd_midi_playing(b->snd_b, 0x10E);
    return 0;
}

/* 8C09AA1C: after start frames the boss lets an arm shot go now and then: it sets bit 0 of the arm flag of the
   side (+5 or +6, by the shot count's bit 0) and waits the gap of the difficulty (18, 12 or 6 frames) */
void boss1_fire(Boss1 *b, Uint16 start)
{
    Uint16 gaps[3] = {18, 12, 6};

    if (start < b->fire_time) {
        if (b->fire_gap == 0) {
            if ((b->fire_count & 1) != 0) {
                b->arm_a |= 1;
            } else {
                b->arm_b |= 1;
            }
            b->fire_count++;
            b->fire_gap = gaps[DAT_8c174e18];
        } else {
            b->fire_gap--;
        }
    }
    b->fire_time++;
}

/* 8C09AA88: a spin_create burst (flags 2, matrix +0x248) like boss1_spin_a's */
void boss1_spin_b(Boss1 *b)
{
    Uint32 r1;
    Uint32 r2;

    r1 = rand16();
    r2 = rand16();
    spin_create(2, b->glow_a, b->glow_b, 0.025f, b, &b->spin_stop, b->m_248, r1 & 0x7FFF, r2);
}

/* 8C09AAF4: the first boss's update: a 0x1B-state machine (state at +0). It ends the boss's hit bars (stage_bar_set for
   its three hit parts while they are hittable), goes to state 0x18 when its body has no hit points left before 0x18, and
   then:
   0 start; 1 waits for the stage's camera tween (flag 0x35) and starts it; 2 waits 300 frames (a music cue) and for its
   motion, then makes the boss timer (100 seconds) and goes in; 3 one more 30 frames, then its arm shots (boss1_arms);
   4 sets the first sweep up; 5 sweeps (boss1_sweep) while its motion plays; 6 sweeps its aim, turns it by aim_turn_to
   and fires rings of bolts and follow sprites (up to 0x4B0 frames, or 9 when the arm is gone); 7 the pose; 8 the pose;
   9, 0xA the arm gone; 0xB the glow and the spins; 0xC, 0xD the core's ring of bolts (0xD); 0xE, 0xF; 0x10, 0x11 the core
   gone; 0x12, 0x13 the fold to the middle (by a cosine); 0x14 the second machine (boss1_phase); 0x15 waits for the end of
   the boss timer; 0x16, 0x17 it falls; 0x18, 0x19 the end: bullets and a boss blast; 0x1A ends the task (players_dec_26).
   Last it moves its sound, draws the core's matrix, and steps the motions */
void boss1_update(void *work)
{
    Boss1 *b = work;
    NJS_POINT2 scale = {2.0f, 2.0f};
    NJS_POINT3 vel19;
    NJS_POINT3 pos19;
    NJS_POINT3 pos18;
    NJS_POINT3 vel18;
    NJS_POINT3 pos10;
    NJS_POINT3 vel10;
    NJS_POINT3 posd;
    NJS_POINT3 pos6;
    Sint32 ang;
    Float f;
    Uint8 c;
    Uint16 t;
    Uint32 fl;
    Float size;

    if ((b->hit_body.kind & 2) == 0) {
        stage_bar_set(&b->hit_body);
    }
    if ((b->hit_arm.kind & 2) == 0) {
        stage_bar_set(&b->hit_arm);
    }
    if ((b->hit_core.kind & 2) == 0) {
        stage_bar_set(&b->hit_core);
    }
    if (b->state < 0x18 && b->hit_body.hp == 0) {
        b->state = 0x18;
    }
    if (b->state < 0x1B) {
        switch (b->state) {
        case 0:
            b->angle = 0;
            b->timer = 0;
            b->motion = 0x10;
            b->motion_flags = 0;
            b->step = 0.0f;
            b->frame = 0.0f;
            b->state++;
            break;
        case 1:
            if (stage_state_q.flags[15] == 0) {
                tween_int_start(0x80, &stage_state_q.flags[15], &stage_state_q.cam_ang_add[3], 0, 600);
                b->step = 1.0f;
                snd_midi_play(0, 0x101);
                b->timer = 0;
                b->state++;
            }
            break;
        case 2:
            t = b->timer++;
            if (t == 300) {
                snd_midi_play_wait(0, 2);
            }
            if (b->motion_done != 0) {
                b->angle = 0;
                b->unk_2c8 = 0;
                b->unk_2c9 = 0;
                boss_timer_create(b, &b->unk_2c8, &b->unk_2c9, 100);
                b->motion_flags = 1;
                b->frame = 0.0f;
                b->step = 1.0f;
                b->motion = 0;
                b->motion_done = 0;
                b->state++;
            }
            break;
        case 3:
            t = b->timer++;
            if (t > 30) {
                boss1_arms(b, 1, 1);
                b->state++;
            }
            break;
        case 4:
            if (b->frame == 0.0f) {
                b->aim_ang = 0x8000;
                b->aim_step = 0;
                b->angle = 0;
                b->angle_step = 0;
                b->motion = 1;
                b->step = 0.5f;
                b->motion_flags = 0;
                b->frame = 0.0f;
                b->state++;
                snd_midi_play(0, 0x102);
            }
            break;
        case 5:
            if (b->frame == 17.5f) {
                snd_midi_play(0, 0x103);
            }
            boss1_sweep(b);
            if (b->motion_done != 0) {
                b->motion = 2;
                b->motion_flags = 1;
                b->frame = 0.0f;
                b->step = 0.5f;
                b->timer = 0;
                b->unk_2c8 = 1;
                b->unk_ac = 1;
                b->aim_rand = rand16();
                b->hit_arm.kind &= 0xFF7D;
                b->state++;
            }
            break;
        case 6:
            if (b->hit_arm.hp == 0) {
                b->state = 9;
            } else if (b->timer > 0x4B0) {
                b->state = 7;
            } else {
                if (b->angle_step < 0x80) {
                    b->angle_step++;
                }
                boss1_wobble(b);
                boss1_sweep(b);
                if (b->aim_step < 0x100) {
                    b->aim_step += 0x10;
                }
                b->aim_ang = aim_turn_to(2, b->aim, b->aim_ang, b->aim_step);
                if (b->aim_ang > 0) {
                    if (b->aim_ang < 0x7000) {
                        b->aim_ang = 0x7000;
                    }
                } else if (b->aim_ang > -0x7000) {
                    b->aim_ang = -0x7000;
                }
                if ((b->timer & 7) == 0) {
                    pos6.x = b->aim[0];
                    ang = b->aim_ang;
                    pos6.y = b->aim[1];
                    pos6.z = 1.0003f;
                    if (DAT_8c174e18 == 2) {
                        if ((b->timer & 8) == 0) {
                            bolt_aim_b(0.75f, 0x11, &pos6, ang + 0x800);
                            bolt_aim_b(0.75f, 0x11, &pos6, ang + 0x1800);
                            bolt_aim_b(0.75f, 0x11, &pos6, ang - 0x800);
                            bolt_aim_b(0.75f, 0x11, &pos6, ang - 0x1800);
                        } else {
                            bolt_aim_b(0.75f, 0x11, &pos6, ang + 0x2000);
                            bolt_aim_b(0.75f, 0x11, &pos6, ang + 0x1000);
                            bolt_aim_b(0.75f, 0x11, &pos6, ang);
                            bolt_aim_b(0.75f, 0x11, &pos6, ang - 0x1000);
                            bolt_aim_b(0.75f, 0x11, &pos6, ang - 0x2000);
                        }
                    } else if ((b->timer & 8) == 0) {
                        bolt_aim_b(0.75f, 0x11, &pos6, ang + 0x1000);
                        bolt_aim_b(0.75f, 0x11, &pos6, ang - 0x1000);
                    } else {
                        bolt_aim_b(0.75f, 0x11, &pos6, ang + 0x2000);
                        bolt_aim_b(0.75f, 0x11, &pos6, ang);
                        bolt_aim_b(0.75f, 0x11, &pos6, ang - 0x2000);
                    }
                }
                if ((b->timer & 3) == 0) {
                    follow_create(0, 0x1870000, b, b->aim, (Float *)&scale, b->rot[1]);
                }
                if ((g_frame_run & 3) == 0) {
                    b->aim_rand = rand16();
                }
                boss1_fire(b, 60);
                b->timer++;
            }
            break;
        case 7:
            b->arm_a = 0x40;
            b->arm_b = 0x40;
            b->unk_ac = 0;
            b->hit_arm.flag = 0;
            b->motion = 3;
            b->motion_flags = 0;
            b->frame = 0.0f;
            b->step = 0.5f;
            b->motion_done = 0;
            b->state++;
            snd_midi_play(0, 0x104);
            /* fall through */
        case 8:
            if (b->motion_done != 0) {
                b->motion = 0;
                b->motion_flags = 0;
                b->frame = 0.0f;
                b->step = 1.0f;
                b->state = 0xB;
            }
            boss1_wobble(b);
            break;
        case 9:
            b->arm_a = 0x80;
            b->arm_b = 0x80;
            boss1_hurt(b);
            b->state++;
            /* fall through */
        case 10:
            if (b->motion_done != 0) {
                b->motion = 0;
                b->motion_flags = 0;
                b->frame = 0.0f;
                b->step = 1.0f;
                b->state++;
            }
            break;
        case 0xB:
            if (b->motion_done != 0) {
                boss1_arms(b, 0, 0);
                b->angle_step = 0;
                b->motion = 4;
                b->motion_flags = 0;
                b->frame = 0.0f;
                b->step = 0.5f;
                b->step2 = 0.5f;
                b->spin_stop = 0;
                b->glow_a = 2.5f;
                b->glow_b = 0.0075f;
                b->glow_c = 0.0f;
                b->glow_id = 0x10A00;
                b->glow_scale = 0.5f;
                snd_midi_play(0, 0x105);
                b->timer = 0;
                b->state++;
            }
            break;
        case 0xC:
            if (b->timer == 30) {
                snd_midi_play((NJS_POINT3 *)b->pos, 0x10D);
            }
            t = b->timer++;
            if (t > 30) {
                if (b->glow_a < 7.5f) {
                    b->glow_a += 0.035f;
                }
                if (b->glow_b < 0.02f) {
                    b->glow_b += 0.000125f;
                }
                boss1_spin_b(b);
                if (b->glow_alpha < 0xFC) {
                    b->glow_alpha += 4;
                }
                if (b->glow_scale < 3.0f) {
                    b->glow_scale += 0.025f;
                }
            }
            if (b->frame == 20.0f) {
                snd_midi_play(0, 0x106);
            }
            if (b->frame > 20.0f) {
                b->step *= 0.95f;
                b->step2 *= 0.95f;
            }
            if (b->angle_step < 0x80) {
                b->angle_step++;
            } else {
                wave_spawn(0x84, b->wave, 0, 31, 1.0f, 1.0f, 7.5f);
                b->timer = 0;
                b->step = 0.0f;
                b->step2 = 0.0f;
                b->unk_fd = 1;
                b->spin_stop = 1;
                b->glow_c = 2.5f;
                b->glow_id = 0x10900;
                b->glow_scale = 17.5f;
                b->snd_a = snd_shot_play((NJS_POINT3 *)b->pos, 0x109);
                b->state++;
            }
            boss1_wobble(b);
            boss1_point(b);
            break;
        case 0xD:
            if (b->hit_core.hp == 0) {
                b->unk_fe = 0;
                b->glow_alpha = 0;
                b->state = 0x10;
            } else {
                if (b->glow_scale > 3.0f && (b->glow_scale -= 0.5f, b->glow_scale <= 5.0f)) {
                    b->glow_scale = 3.0f;
                    b->glow_id = 0x10A00;
                }
                if (b->timer > 0x4B0) {
                    b->state = 0xE;
                } else {
                    boss1_wobble(b);
                    boss1_point(b);
                    if ((b->timer & 7) == 0) {
                        ang = (Sint32)(32768.0f - njSin(b->angle) * 8192.0f);
                        posd.x = b->point[0];
                        posd.y = b->point[1];
                        posd.z = 1.0003f;
                        if (DAT_8c174e18 == 2) {
                            c = (b->timer >> 4) & 0xFF;
                            c = (Sint8)c % 4;
                        } else {
                            c = (b->timer >> 4) & 0xFF;
                            c = (Sint8)c % 3;
                        }
                        if (c != 0) {
                            bolt_aim_b(0.65f, 0x22, &posd, ang - 0x2C00);
                        }
                        if (c != 1) {
                            bolt_aim_b(0.65f, 0x22, &posd, ang - 0x2400);
                        }
                        if (c != 2) {
                            bolt_aim_b(0.65f, 0x22, &posd, ang - 0x1C00);
                        }
                        if (c != 0) {
                            bolt_aim_b(0.65f, 0x22, &posd, ang - 0x1400);
                        }
                        if (c != 1) {
                            bolt_aim_b(0.65f, 0x22, &posd, ang - 0xC00);
                        }
                        if (c != 2) {
                            bolt_aim_b(0.65f, 0x22, &posd, ang - 0x400);
                        }
                        if (c != 0) {
                            bolt_aim_b(0.65f, 0x22, &posd, ang + 0x400);
                        }
                        if (c != 1) {
                            bolt_aim_b(0.65f, 0x22, &posd, ang + 0xC00);
                        }
                        if (c != 2) {
                            bolt_aim_b(0.65f, 0x22, &posd, ang + 0x1400);
                        }
                        if (c != 0) {
                            bolt_aim_b(0.65f, 0x22, &posd, ang + 0x1C00);
                        }
                        if (c != 1) {
                            bolt_aim_b(0.65f, 0x22, &posd, ang + 0x2400);
                        }
                        if (c != 2) {
                            bolt_aim_b(0.65f, 0x22, &posd, ang + 0x2C00);
                        }
                    }
                    boss1_fire(b, 60);
                    b->timer++;
                }
            }
            break;
        case 0xE:
            b->arm_a = 0x40;
            b->arm_b = 0x40;
            b->unk_fd = 0;
            b->hit_core.flag = 0;
            snd_midi_play(0, 0x107);
            snd_shot_stop(b->snd_a);
            b->snd_a = -1;
            b->state++;
            /* fall through */
        case 0xF:
            if (b->unk_ff != 0 && b->frame > 52.5f) {
                b->unk_ff = 0;
            }
            if (b->glow_alpha != 0) {
                b->glow_alpha -= 4;
            }
            if (b->step < 0.5f) {
                b->step += 0.05f;
                b->step2 = b->step;
            }
            if (b->motion_done != 0) {
                b->state = 0x12;
                b->glow_alpha = 0;
            }
            boss1_wobble(b);
            break;
        case 0x10:
            pos10.x = b->pos[0];
            pos10.y = b->pos[1];
            pos10.z = 10.0f;
            vel10.x = 0.25f;
            vel10.y = 0.25f;
            vel10.z = 0.0f;
            bullet_burst_a(&pos10, &vel10);
            snd_shot_play((NJS_POINT3 *)b->pos, 0x108);
            ((Uint8 *)&stage_state_q)[0x2C] |= 2;
            b->arm_a = 0x80;
            b->arm_b = 0x80;
            b->motion = 0xC;
            b->motion_flags = 0;
            b->frame = 0.0f;
            b->step = 0.5f;
            snd_shot_stop(b->snd_a);
            b->snd_a = -1;
            b->state++;
            /* fall through */
        case 0x11:
            if (b->motion_done != 0) {
                b->state++;
            }
            break;
        case 0x12:
            boss1_arms(b, 1, 0);
            b->motion = 0;
            b->motion_flags = 1;
            b->frame = 0.0f;
            b->step = 1.0f;
            b->angle = 0;
            b->angle_step = 0;
            b->sub = 0;
            b->timer = 0;
            b->save_pos[0] = b->pos[0];
            b->save_pos[1] = b->pos[1];
            b->save_pos[2] = b->pos[2];
            b->save_rot[0] = b->rot[0];
            b->save_rot[1] = b->rot[1];
            b->save_rot[2] = b->rot[2];
            b->state++;
            /* fall through */
        case 0x13:
            if (b->angle < 0x8000) {
                b->angle += 0x120;
                f = (njCos(b->angle) + 1.0f) * 0.5f;
                b->pos[0] = b->save_pos[0] * f;
                b->pos[1] = b->save_pos[1] * f + (1.0f - f) * 20.5f;
                b->rot[1] = (Sint32)((1.0f - f) * 32768.0f + (Float)b->save_rot[1] * f);
            } else {
                b->pos[0] = 0.0f;
                b->pos[1] = 20.5f;
                b->state++;
            }
            break;
        case 0x14:
            if (boss1_phase(b) != 0) {
                b->motion = 8;
                b->motion_flags = 0;
                b->frame = 0.0f;
                b->step = 0.0f;
                b->state = 0x15;
            }
            if (DAT_8c174e18 == 2) {
                boss1_fire(b, 300);
            } else {
                boss1_fire(b, 600);
            }
            break;
        case 0x15:
            if (b->unk_2c9 != 0) {
                b->state = 0x16;
            }
            break;
        case 0x16:
            ships_q[0]->flags1 |= 0x40;
            ships_q[1]->flags1 |= 0x40;
            b->step = 0.5f;
            b->hide = 1;
            b->arm_a = 0x40;
            b->arm_b = 0x40;
            b->hit_body.kind |= 0x82;
            b->fall = 0.0f;
            b->state++;
            /* fall through */
        case 0x17:
            if (b->fall < 0.5f) {
                b->fall += 0.0025f;
            }
            b->pos[1] += b->fall;
            if (b->pos[1] > 82.5f) {
                b->state = 0x1A;
            }
            break;
        case 0x18:
            snd_midi_stop(b->snd_b);
            b->snd_b = -1;
            ships_q[0]->flags1 |= 0x40;
            ships_q[1]->flags1 |= 0x40;
            pos18.x = b->pos[0];
            pos18.y = b->pos[1];
            pos18.z = 15.0f;
            vel18.x = 0.0f;
            vel18.y = 0.0f;
            vel18.z = 0.0f;
            bullet_burst_a(&pos18, &vel18);
            snd_midi_play(0, 0x108);
            ((Uint8 *)&stage_state_q)[0x2C] |= 2;
            b->arm_a = 0x80;
            b->arm_b = 0x80;
            b->unk_ad = 0;
            b->motion = 0xE;
            b->step = 0.4f;
            b->motion_flags = 0;
            b->frame = 0.0f;
            bonus_keep_set(1);
            b->flash = 0;
            b->flash2 = 0.0f;
            b->unk_2c9 = 1;
            b->timer = 0;
            b->state++;
            /* fall through */
        case 0x19:
            if ((b->timer & 1) == 0) {
                pos19.x = rand_f() * 12.5f + b->pos[0];
                pos19.y = rand_f() * 5.0f + b->pos[1] - 2.5f;
                pos19.z = b->pos[2];
                vel19.x = rand_f() * 0.25f;
                vel19.y = rand_f() * 0.5f - 1.25f;
                vel19.z = 0.0f;
                fl = 0x22;
                if ((b->timer & 2) != 0) {
                    fl |= 0x80;
                }
                size = rand_f();
                bullet_create(fl, &pos19, &vel19, rand16(), (rand16() & 0x1FF) - 0x100, 0.0f, 0.95f,
                              size * 0.25f + 1.25f);
            }
            if (b->timer == 0xB4) {
                boss_blast_create(b, &b->m_body, 1.0f);
            }
            b->pos[2] -= 0.1f;
            b->timer++;
            break;
        case 0x1A:
            players_dec_26();
            task_end(b);
            return;
        }
    }
    if (b->snd_a != -1) {
        snd_shot_move(b->snd_a, (NJS_POINT3 *)b->pos);
    }
    if (b->unk_ff == 0 && b->unk_fe != 0) {
        njPushMatrixEx();
        njSetMatrix(0, &b->m_core);
        njTranslate(0, 0.0f, 0.375f, -0.375f);
        njGetMatrix(&b->m_core);
        njPopMatrixEx();
    }
    b->motion_done = motion_step(b->motion_flags, 0x30000, b->motion, &b->frame, b->step);
    motion_step(0, 0x30003, 0, &b->frame2, b->step2);
}

/* 8C09BF44: the task's end: closes the nodes (Ghidra's list has no routine here; it is inside boss1_update's range) */
void boss1_end(Boss1 *b)
{
    model_nodes_close(b->nodes);
}

/* 8C09BF58: a node's before-routine: puts the body's hit part in the hit list while the body is not hidden */
void boss1_node_hit(Boss1 *b)
{
    if (b->hide == 0) {
        hit_list_add(3, &b->hit_body);
    }
}

/* 8C09BF78: makes the first boss (task boss1_update, draw boss1_draw, work 0x2D0, list 3): the model's nodes with the
   five before-routines, its place (0, 20, 0), angles 0x3280, 0x8000, 0, motion 0 held, and the three hit parts (the
   body 1200 hit points, or 1800 when the stage's byte +0x18 is set; the arm 250; the core 400); the end routine
   closes the nodes */
void boss1_create(void)
{
    Boss1 *b;

    b = task_create(boss1_update, boss1_draw, 0x2D0, 3);
    if (b != 0) {
        ((Task *)b - 1)->end = (void (*)(void *))boss1_end;
        b->nodes = model_nodes_open(0x30000);
        b->nodes[1].before = (void (*)(void *))boss1_node_hit;
        b->nodes[5].before = (void (*)(void *))boss1_node_hide_core;
        b->nodes[6].before = (void (*)(void *))boss1_node_save_core;
        b->nodes[10].before = (void (*)(void *))boss1_node_hide_arm;
        b->nodes[11].before = (void (*)(void *))boss1_node_save_arm;
        b->snd_a = -1;
        b->snd_b = -1;
        b->state = 0;
        b->hide = 0;
        b->pos[0] = 0.0f;
        b->pos[1] = 20.0f;
        b->pos[2] = 0.0f;
        b->rot[0] = 0x3280;
        b->rot[1] = 0x8000;
        b->rot[2] = 0;
        b->unk_30[0] = 0.0f;
        b->unk_30[1] = 0.0f;
        b->unk_30[2] = 0.0f;
        b->motion_flags = 1;
        b->frame = 0.0f;
        b->step = 1.0f;
        b->motion = 0;
        b->motion_done = 0;
        b->unk_ad = 1;
        b->unk_fe = 1;
        b->frame2 = 0.0f;
        b->step2 = 0.0f;
        b->glow_alpha = 0;
        b->glow_scale = 0.25f;
        b->unk_ff = 1;
        b->flash = 0;
        b->flash_scale = 0.0f;
        b->flash2 = 0.0f;
        obj_make(b, &b->hit_body, 0x35, stage_state_q.unk_18 == 0 ? 0x4B0 : 0x708, 1, DAT_8c0e6f2c, DAT_8c0e6f94);
        b->hit_body.kind |= 0x82;
        obj_make(b, &b->hit_arm, 0x35, 0xFA, 1, DAT_8c0e700c, DAT_8c0e7084);
        b->hit_body.kind |= 0x82;
        b->unk_ac = 0;
        obj_make(b, &b->hit_core, 0x36, 400, 1, DAT_8c0e70ac, DAT_8c0e70b4);
        b->hit_body.kind |= 0x82;
        b->unk_fd = 0;
    }
}

/* 8C09C1D4: an arm shot's draw (task 8C09C2A4, work 0x94, list 3): its model (bank 3, model 2) turned by its angles at
   its place, then its hit part (+0x54) put in the list at its second place */
void boss1_arm_draw(void *work)
{
    Boss1Arm *a = work;

    njPushMatrixEx();
    njTranslate(0, a->pos[0], a->pos[1], a->pos[2] - (Float)DAT_8c1e7e90->dist);
    njRotateX(0, a->rot[0]);
    njRotateY(0, a->rot[1]);
    njRotateZ(0, a->rot[2]);
    ((Uint8 *)a)[1] = obj_model_draw(0x8000001, 0x30002, (DrawObj *)&a->hit);
    njPopMatrixEx();
    njPushMatrixEx();
    njTranslate(0, a->pos2[0], a->pos2[1], a->pos2[2] - (Float)DAT_8c1e7e90->dist);
    hit_list_add(3, &a->hit);
    njPopMatrixEx();
}
