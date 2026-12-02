/* big_boss.c: the big boss (big_boss.h): its update (big_boss_update: the states of its fight, its sounds and its arms'
   pieces), its arms' steps (big_boss_arm_step, which bring out a piece as its hit points run out), its move (big_boss_move:
   the pieces of its points, its turn and offsets, its three orbs and its arms), its six points (big_boss_point), the hooks of
   its model (the arms' scales and the points), its draw (big_boss_draw: its model, its glow, its hit object and its arms) and
   its make (big_boss_make: its hit object, its six points, its circle, its arms' areas and its arms). */
#include "sdk.h"
#include "task.h"
#include "collide.h"
#include "object.h"
#include "model.h"
#include "sprite.h"
#include "ikmath.h"
#include "piece_fx.h"
#include "sound.h"
#include "stage_bar.h"
#include "boss_arm.h"
#include "boss_core.h"
#include "body.h"
#include "bullet.h"
#include "script.h"
#include "big_boss.h"

#define BIG_BOSS_I32(p, o) (*(Sint32 *)((Uint8 *)(p) + (o)))   /* a word of a struct (by its offset) */
#define BIG_BOSS_U16(p, o) (*(Uint16 *)((Uint8 *)(p) + (o)))   /* a halfword of a struct (by its offset) */
#define BIG_BOSS_U8(p, o) (*(Uint8 *)((Uint8 *)(p) + (o)))     /* a byte of a struct (by its offset) */

extern NJS_POINT3 DAT_8c0f6b70;             /* 8C0F6B70: the point the six are placed from (0, -33, 0) */
extern NJS_POINT3 DAT_8c0f6b7c;             /* 8C0F6B7C: the point the draw's first place is made from (0, 0, 0) */
extern NJS_POINT3 DAT_8c0f6b88;             /* 8C0F6B88: the point the draw's second place is made from (0, 0, 0) */
extern NJS_POINT2 DAT_8c0f6b94;             /* 8C0F6B94: the scale of the glow (3.25, 3.25) */
extern HitPart DAT_8c0f6b9c[];              /* 8C0F6B9C: the big boss's hit parts (both of its object's lists) */
extern NJS_POINT3 DAT_8c200e08;             /* 8C200E08: the draw's first place (point_to_field, z zero) */
extern NJS_POINT3 DAT_8c200dfc;             /* 8C200DFC: the move's centre, and the draw's second place (point_to_field, z zero) */
extern Uint8 DAT_8c174e18;                  /* 8C174E18: the stage's setting: 0 gives the big boss 600 hit points, else 800 */
extern void FUN_8c0beb30(Sint32 kind, NJS_POINT3 *p, Sint32 angle, Float f);   /* 8C0BEB30: not named yet */
extern void big_boss_end(void *work);       /* 8C0BE038: the big boss's end, the task's end routine (not named yet) */
extern void FUN_8c0be554(BigBoss *b, Sint32 angle, Uint8 kind);   /* 8C0BE554: not named yet (state 1's twelve steps) */

/* 8C0BD2F4: an arm's step (the arm a of the boss b): with its count of pieces gone below 4, the next piece whose hit points
   have run out goes (its angle 0x4000, the count up, the piece after it made hittable: its kind's 0x80 and 0x02 cleared, or
   when it was the last, the boss's own kind cleared); a piece still hurt gets the angle (80 - hp) << 14 / 80. At count 4
   the arm's fraction grows by 0.01 up to 1 */
void big_boss_arm_step(BigBoss *b, BossArm *a)
{
    Uint8 k = a->count;

    if (k == 4) {
        if (a->unk_04 < 1.0f) {
            a->unk_04 = a->unk_04 + 0.01f;
        }
    } else if (a->piece[k].hp == 0) {
        a->angle[k] = 0x4000;
        a->count = a->count + 1;
        if (a->count < 4) {
            a->piece[a->count].kind = a->piece[a->count].kind & 0xFF7D;
        } else {
            b->hit.kind = b->hit.kind & 0xFF7D;
        }
    } else {
        a->angle[k] = ((0x50 - (Sint32)a->piece[k].hp) << 14) / 0x50;
    }
}

/* 8C0BD3B8: the work's point i (of its six, 12 bytes each at +0x67C): its place from point_to_field of the constant point,
   its z zero */
void big_boss_point(BigBoss *b, Sint32 i)
{
    NJS_POINT3 p = DAT_8c0f6b70;

    point_to_field(&p, (NJS_POINT2 *)&b->pts[i]);
    b->pts[i].z = 0.0f;
}

/* 8C0BD40C: the arm i's scale in the boss's model (the hook of its node): the matrix scaled to (1, 1, the arm's fraction) */
void big_boss_arm_scale(BigBoss *b, Sint32 i)
{
    njScale(0, 1.0f, 1.0f, b->arms[i].unk_04);
}

/* 8C0BD430, 8C0BD448, 8C0BD43C: the model hooks of the arms 0, 1 and 2 (the work is the argument): each scales its arm */
void big_boss_arm_scale_0(void *arg)
{
    big_boss_arm_scale(arg, 0);
}

void big_boss_arm_scale_1(void *arg)
{
    big_boss_arm_scale(arg, 1);
}

void big_boss_arm_scale_2(void *arg)
{
    big_boss_arm_scale(arg, 2);
}

/* 8C0BD454 .. 8C0BD490: the model hooks of the six points (the work is the argument): each makes its point i */
void big_boss_point_0(void *arg)
{
    big_boss_point(arg, 0);
}

void big_boss_point_1(void *arg)
{
    big_boss_point(arg, 1);
}

void big_boss_point_2(void *arg)
{
    big_boss_point(arg, 2);
}

void big_boss_point_3(void *arg)
{
    big_boss_point(arg, 3);
}

void big_boss_point_4(void *arg)
{
    big_boss_point(arg, 4);
}

void big_boss_point_5(void *arg)
{
    big_boss_point(arg, 5);
}

/* 8C0BD49C: the big boss's draw (the task's draw). While the core's flag 0x27 is set, in the core's matrix: its first place
   (point_to_field of the constant, z zero) moved by its offsets (x, 0, z), turned by its turn and scaled to (1, 0.5, 1),
   its model drawn there; then the glow (a sprite at depth 1.001) when its hit object has points, is not in its 0x02 kind
   and has its flag bits; its hit object put in list 3; each arm drawn, the boss turned a quarter and then a quarter more
   between them */
void big_boss_draw(void *work)
{
    BigBoss *b = work;
    BossCore *core = b->core;
    NJS_POINT3 p;
    NJS_POINT2 scale;

    if (core->flag_27 != 0) {
        njPushMatrixEx();
        njSetMatrix(0, (NJS_MATRIX *)((Uint8 *)core + 0xF4));
        p = DAT_8c0f6b7c;
        point_to_field(&p, (NJS_POINT2 *)&DAT_8c200e08);
        DAT_8c200e08.z = 0.0f;
        njTranslate(0, b->off_x, 0.0f, b->off_z);
        njRotateY(0, b->turn);
        njScale(0, 1.0f, 0.5f, 1.0f);
        p = DAT_8c0f6b88;
        point_to_field(&p, (NJS_POINT2 *)&DAT_8c200dfc);
        DAT_8c200dfc.z = 0.0f;
        model_draw_nodes(0x48000000, 0x20002, b->nodes, b);
        if (b->hit.hp != 0 && (b->hit.kind & 2) == 0 && (b->hit.flag & 0xF) != 0) {
            scale = DAT_8c0f6b94;
            sprite_draw_here_z(1.001f, 0x1000000, 0x10A02, &scale, 0);
        }
        hit_list_add(3, &b->hit);
        boss_arm_draw(b, &b->arms[0]);
        njRotateY(0, 0x5555);
        boss_arm_draw(b, &b->arms[1]);
        njRotateY(0, 0x5555);
        boss_arm_draw(b, &b->arms[2]);
        njPopMatrixEx();
    }
}

/* 8C0BD64C: the big boss's move (its update's steps). While its flag 0x46 is set and its timer is a multiple of 4, each
   of its six points whose pair's byte is set gets a piece: FUN_8c0beb30 (kind 0x11 or 0x22, by the point's parity, at its
   angle) and a piece spawned there (kind 7 or 4, speed 0.25, size 20). Then it turns: its angle by twice the core's speed
   (word +0x54), its offsets x and z (its radius times the sine and cosine of it), its turn by minus three times that speed,
   its pitch and base angle, the core's x (minus its radius times the sine of the pitch and speed sixteen times, 1.75).
   Its three angles go by the base angle, its three orbs are polar points of 8 round the centre 8C200DFC, and its three
   arms step (big_boss_arm_step) */
void big_boss_move(BigBoss *b)
{
    BossCore *core = b->core;
    Sint32 a;
    Sint32 i;
    Uint8 idx;
    Uint8 odd;
    NJS_POINT3 tmp;

    if (b->flag_46 != 0 && (b->timer & 3) == 0) {
        a = b->base_angle - 0x1555;
        for (i = 0; i < 6; i++) {
            idx = ((i + 1) % 6) / 2;
            if (b->lit[idx] != 0) {
                odd = i & 1;
                FUN_8c0beb30(odd ? 0x22 : 0x11, &b->pts[i], a, 0.5f);
                piece_spawn(odd ? 4 : 7, b, &b->pts[i], 0.25f, 20.0f);
            }
            a = a - 0x2AAA;
        }
    }
    BIG_BOSS_I32(b, 0x98) = BIG_BOSS_I32(b, 0x98) + BIG_BOSS_I32(core, 0x54) * 2;
    b->off_x = b->radius * njSin(b->angle);
    b->off_z = b->radius * njCos(b->angle);
    b->zero_94 = 0.0f;
    b->turn = b->turn - BIG_BOSS_I32(core, 0x54) * 3;
    b->pitch = BIG_BOSS_I32(core, 0x10) + b->angle;
    b->base_angle = -(BIG_BOSS_I32(core, 0x10) + b->turn);
    core->pos[0] = -b->radius * njSin(b->pitch + BIG_BOSS_I32(core, 0x54) * 16) * 1.75f;
    b->ang[0] = b->base_angle;
    b->ang[1] = b->base_angle - 0x5555;
    b->ang[2] = b->base_angle - 0xAAAA;
    for (i = 0; i < 3; i++) {
        polar_point(8.0f, b->ang[i], &tmp);
        b->orb[i].x = DAT_8c200dfc.x + tmp.x;
        b->orb[i].y = DAT_8c200dfc.y + tmp.y;
        b->orb[i].z = 0.0f;
    }
    big_boss_arm_step(b, &b->arms[0]);
    big_boss_arm_step(b, &b->arms[1]);
    big_boss_arm_step(b, &b->arms[2]);
}

/* 8C0BE04C: makes the big boss for a core (task big_boss_update, draw big_boss_draw, list 3, work 0x6C4): the core as its
   owner, its model (model_nodes_open 0x20002) with the hooks of its arms and points, its task's end (big_boss_end), its
   midi port none, its move's values 0; its hit object (obj_make, team 0x35, hit points 600 or 800 by the stage's setting, power
   1, the parts 8C0F6B9C) with kind 0x82; its circle of 16 points of radius 45 (box_init: its area); its three arms' areas:
   each an eight-point box of a circle of 22 round the centre (its first point at the origin), turned from the sources; and
   its three arms (boss_arm_make) */
void big_boss_make(BossCore *core)
{
    BigBoss *b = task_create(big_boss_update, big_boss_draw, 0x6C4, 3);
    Uint8 n;
    Uint8 i;
    Uint8 j;
    Sint32 angle;
    Sint32 th;
    Float s;

    if (b != 0) {
        b->core = core;
        b->nodes = model_nodes_open(0x20002);
        b->nodes[2].before = big_boss_arm_scale_0;
        b->nodes[3].before = big_boss_arm_scale_2;
        b->nodes[4].before = big_boss_arm_scale_1;
        b->nodes[5].before = big_boss_point_0;
        b->nodes[6].before = big_boss_point_2;
        b->nodes[7].before = big_boss_point_4;
        b->nodes[8].before = big_boss_point_1;
        b->nodes[9].before = big_boss_point_3;
        b->nodes[10].before = big_boss_point_5;
        ((Task *)b - 1)->end = big_boss_end;
        b->midi_port = -1;
        b->zero_94 = 0.0f;
        b->off_z = 0.0f;
        b->off_x = 0.0f;
        b->state = 0;
        obj_make(b, &b->hit, 0x35, DAT_8c174e18 == 0 ? 600 : 800, 1, DAT_8c0f6b9c, DAT_8c0f6b9c);
        b->hit.kind = b->hit.kind | 0x82;
        angle = 0;
        n = 0;
        do {
            s = njSin(angle);
            b->circle[n][0] = -s * 45.0f;
            s = njCos(angle);
            n = n + 1;
            b->circle[n - 1][1] = s * 45.0f;
            angle = angle + 0x1000;
        } while (n < 16);
        box_init(&b->area, &b->circle[0][0], 16);
        b->area.flags = b->area.flags | 1;
        for (i = 0; i < 3; i++) {
            th = 0x5555 * i;
            b->arm_src[i][0] = 0.0f;
            b->arm_src[i][1] = 0.0f;
            b->arm_src[i + 3][0] = 0.0f;
            b->arm_src[i + 3][1] = 0.0f;
            for (j = 1; j < 8; j++) {
                s = njSin(th);
                b->arm_src[i][2 * j] = -s * 22.0f;
                b->arm_src[i + 3][2 * j] = -s * 22.0f;
                s = njCos(th);
                b->arm_src[i][2 * j + 1] = s * 22.0f;
                b->arm_src[i + 3][2 * j + 1] = s * 22.0f;
                th = th + 0xE38;
            }
            box_init(&b->arm_box[i], &b->arm_src[i + 3][0], 8);
        }
        boss_arm_make(b, &b->arms[0]);
        boss_arm_make(b, &b->arms[1]);
        boss_arm_make(b, &b->arms[2]);
    }
}

/* 8C0BD900: the big boss's update (its task, list 3). While its core's task is not dying: its stage bar event (stage_bar_set,
   its hit object), then its state. A state 2 or 3 goes to 4 when its hit object has run out and the core's byte 0x25 is clear
   (which it then sets), or to 5 when that byte is set. The states: 0 the start (radius and speed 0, its sound ports none,
   its angle 0x8000 and turn -0x8000); 1 once the core's state is 16 or more: its arms' first pieces are hittable, fourteen
   calls of FUN_8c0be554 (not named yet) set up its parts, its music starts (snd_midi_play 0x104, then the port of 0x106),
   its arms' task is made (boss_arms_make), the core's byte 0x24 is set; 2 the first fight: at 200 frames a sound fades, the
   core's word 0x50 is negated in phase 1 or 2, its lit bytes are set; its radius grows by its speed (up to 9, then state 3);
   3 the second part: from 0x1C2 frames on, an arm with more than three pieces gone starts a beam (lbeam_make) and a sound
   (60 frames); its radius shrinks to 0 (then the phase goes up and the state is 2); 4 the end: a burst of 21 bullets from the
   centre (bullet_burst_b) and a sound, the core's state up, then 5: the two ships' byte 1 gets 0x40, the stage's flag byte 6
   gets 2, the lit bytes are set, its music and one-shot stop, its music fades out (snd_midi_vol -127 over 0x1000); 6 its move
   while the core's byte 0x58 is clear. Then its sound's frames (+0x4A: its MIDI port stops at 0), its music move and its
   one-shot move. When the core is dying the task ends (task_end). */
void big_boss_update(void *work)
{
    BigBoss *b = work;
    BossCore *core = b->core;
    Uint16 target;
    Uint16 t;
    NJS_POINT3 pos;
    NJS_POINT3 vel;
    Sint32 i;

    if (((Task *)core - 1)->dying != 0) {
        task_end(work);
        return;
    }
    stage_bar_set(&b->hit);
    if (b->state > 1 && b->state < 4) {
        if (core->unk_24[1] == 0) {
            if (b->hit.hp == 0) {
                b->state = 4;
                core->unk_24[1] = 1;
            }
        } else {
            b->state = 5;
        }
    }
    switch (b->state) {
    case 0:
        b->radius = 0.0f;
        b->speed = 0.0f;
        b->shot_port = -1;
        b->snd_port = -1;
        b->snd_timer = 0;
        b->angle = 0x8000;
        b->turn = -0x8000;
        b->state = b->state + 1;
        break;
    case 1:
        if (core->state >= 16) {
            b->flag_47 = 1;
            FUN_8c0be554(b, 0x0000, 0x80);
            FUN_8c0be554(b, 0x0AAA, 0x81);
            FUN_8c0be554(b, 0x1554, 0x00);
            FUN_8c0be554(b, 0x3552, 0x80);
            FUN_8c0be554(b, 0x3FFC, 0x01);
            FUN_8c0be554(b, 0x5550, 0x80);
            FUN_8c0be554(b, 0x5FFA, 0x01);
            FUN_8c0be554(b, 0x754E, 0x00);
            FUN_8c0be554(b, 0x8AA2, 0x01);
            FUN_8c0be554(b, 0x9FF6, 0x80);
            FUN_8c0be554(b, 0xAAA0, 0x01);
            FUN_8c0be554(b, 0xBFF4, 0x00);
            FUN_8c0be554(b, 0xDFF2, 0x81);
            FUN_8c0be554(b, 0xEA9C, 0x00);
            snd_midi_play(0, 0x104);
            b->midi_port = snd_midi_play(&DAT_8c200dfc, 0x106);
            b->flag_3f0 = 1;
            boss_arms_make(b);
            b->flag_46 = 0;
            b->timer = 0;
            b->phase = 0;
            b->arms[0].piece[0].kind = b->arms[0].piece[0].kind & 0xFF7D;
            b->arms[1].piece[0].kind = b->arms[1].piece[0].kind & 0xFF7D;
            b->arms[2].piece[0].kind = b->arms[2].piece[0].kind & 0xFF7D;
            core->unk_24[0] = 1;
            b->state = b->state + 1;
        }
        break;
    case 2:
        if (b->timer == 200) {
            if (b->phase != 0) {
                BIG_BOSS_I32(core, 0x50) = -BIG_BOSS_I32(core, 0x50);
            }
            b->lit[0] = 0x80;
            b->lit[1] = 0x80;
            b->lit[2] = 0x80;
            b->flag_46 = 0;
            if (b->shot_port != -1) {
                snd_shot_fade(b->shot_port, 120);
                b->shot_port = -1;
            }
        }
        if (b->phase != 0 && b->timer == 0x15E) {
            b->flag_46 = 1;
        }
        t = b->timer;
        b->timer = t + 1;
        if (t > 0x104) {
            if (b->speed < 0.035f) {
                b->speed = b->speed + 0.0005f;
            }
            b->radius = b->radius + b->speed;
            if (b->radius >= 9.0f) {
                b->radius = 9.0f;
                b->speed = 0.0f;
                b->timer = 0;
                b->state = b->state + 1;
            }
        }
        big_boss_move(b);
        break;
    case 3:
        if (b->phase == 0) {
            target = 0x1A9;
        } else if (b->phase == 1) {
            target = 0x433;
        } else {
            target = 0x708;
        }
        if (DAT_8c174e18 != 0 && b->timer > 0x1C2) {
            for (i = 0; i < 3; i++) {
                if (b->arms[i].count > 3 && b->lit[i] == 0x80) {
                    b->lit[i] = 0;
                    lbeam_make(0.75f, 0x11, (Uint8)(Uint32)b, (Sint32)&b->orb[i], (Sint32)&b->ang[i],
                               (Sint32)&b->lit[i], 60, 0);
                    b->snd_port = snd_midi_play(&DAT_8c200dfc, 0x108);
                    b->snd_timer = 60;
                }
            }
        }
        t = b->timer + 1;
        b->timer = t;
        if (t >= target) {
            if (b->speed < 0.035f) {
                b->speed = b->speed + 0.0005f;
            }
            b->radius = b->radius - b->speed;
            if (b->radius <= 0.0f) {
                b->radius = 0.0f;
                b->speed = 0.0f;
                b->timer = 0;
                BIG_BOSS_U16(core, 0x4C) = 3;
                b->phase = b->phase + 1;
                b->state = 2;
            }
        }
        big_boss_move(b);
        break;
    case 4:
        pos.x = DAT_8c200dfc.x;
        pos.y = DAT_8c200dfc.y;
        pos.z = 10.0f;
        vel.x = 0.0f;
        vel.y = 0.0f;
        vel.z = 0.0f;
        bullet_burst_b(&pos, &vel, 21, 1.75f, 1.75f);
        snd_midi_play(&pos, 0x105);
        core->state = core->state + 1;
        b->state = b->state + 1;
        /* falls through */
    case 5:
        ((Uint8 *)DAT_8c1e7e88[0])[1] = ((Uint8 *)DAT_8c1e7e88[0])[1] | 0x40;
        ((Uint8 *)DAT_8c1e7e88[1])[1] = ((Uint8 *)DAT_8c1e7e88[1])[1] | 0x40;
        stage_state_q.flags[6] = stage_state_q.flags[6] | 2;
        b->flag_46 = 0;
        b->flag_47 = 0;
        b->lit[0] = 0x80;
        b->lit[1] = 0x80;
        b->lit[2] = 0x80;
        b->snd_timer = 0;
        snd_midi_stop(b->snd_port);
        b->snd_port = -1;
        snd_shot_stop(b->shot_port);
        b->shot_port = -1;
        b->flag_3f0 = 0;
        snd_midi_vol(b->midi_port, -127, 0x1000);
        b->midi_port = -1;
        b->state = b->state + 1;
        /* falls through */
    case 6:
        if (BIG_BOSS_U8(core, 0x58) == 0) {
            big_boss_move(b);
        }
        break;
    }
    if (b->midi_port != -1) {
        snd_midi_move(b->midi_port, &DAT_8c200dfc);
    }
    if (b->snd_timer != 0) {
        b->snd_timer = b->snd_timer - 1;
        if (b->snd_timer == 0) {
            snd_midi_stop(b->snd_port);
            b->snd_port = -1;
            b->shot_port = snd_shot_play(&DAT_8c200dfc, 0x105);
        }
    }
    if (b->shot_port != -1) {
        snd_shot_move(b->shot_port, &DAT_8c200dfc);
    }
}
