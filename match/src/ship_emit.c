/* ship_emit.c: the sparks a ship gives off. A sequence (ship_seq_create, list 4, work 8 bytes) runs while its ship
   lives and stage flag 2 is clear: it waits, then throws a spark from its side on every fourth step, and ends. */
#include "sdk.h"
#include "task.h"
#include "bolt.h"
#include "bullet.h"
#include "debris.h"
#include "flash.h"
#include "sound.h"
#include "piece_fx.h"
#include "script.h"
#include "ship_emit.h"
#include "sprite.h"
#include "ikmath.h"
#include "light.h"
#include "model.h"
#include "collide.h"
#include "stage2.h"

extern Float rand_f(void);                 /* 8C07954C: -1 to 1 */
extern Uint32 rand16(void);                /* 8C079530: a random 16-bit number */
extern NJS_POINT3 DAT_8c0e802c[];          /* 8C0E802C: the two sides' places (12 bytes each) */
extern Float DAT_8c0e8050[];               /* 8C0E8050: the trail's 24 points (x, y), 8 bytes each */
extern Float DAT_8c0e8044[];               /* 8C0E8044: the colour of the ship's point light (3 floats) */
extern NJS_POINT3 DAT_8c0e8110[];          /* 8C0E8110: the sprite burst's points (12 bytes each) */


/* 8C0A1EF4: a ship's thrust glow at a side (0 left, else right): while its speed there (+0x164 + 4 * side) is
   positive and its byte at +4 + side is 0, a sprite at the side's place, scaled by the speed (up to 4, then 1.125),
   and a second sprite, the speed times the sine of the ship's angle (+0x190), whose angle sets draw_color_a's alpha */
void ship_glow_draw(Uint8 *ship, Uint32 side)
{
    Uint32 flags;
    Float speed;
    Float v;
    NJS_POINT2 sc;
    Uint16 ang;

    if (side == 0) {
        flags = 0x1870000;
    } else {
        flags = 0x1840000;
    }
    side &= 0xFF;
    speed = *(Float *)(ship + 0x164 + side * 4);
    if (speed > 0.0f && ship[4 + side] == 0) {
        if (speed <= 4.0f) {
            speed = speed * 0.25f;
        } else {
            speed = 1.125f;
        }
        njPushMatrixEx();
        v = rand_f() * 0.075f + speed;
        sc.x = v;
        sc.y = v * 0.5f;
        njTranslateEx(&DAT_8c0e802c[side]);
        sprite_draw_here_nearer(2.5f, flags, 0x10A02, &sc, 0);
        ang = *(Uint16 *)(ship + 0x190);
        sc.x = speed * njSin(ang);
        sc.y = sc.x * 0.5f;
        *((Uint8 *)&draw_color_a + 3) = (Uint8)(-1 - (ang >> 6));
        sprite_draw_here_nearer(2.5f, flags | 0x20000000, 0x10901, &sc, 0);
        njPopMatrixEx();
    }
}

/* 8C0A2064: the ship's draw (the task of work 0x7A8, list 3): at its place (the camera's distance taken from z)
   turned by its angles (+0x12C, +0x130, +0x134), whose matrix is kept at +0x368. When either wing's flag nibble
   (+0x1D7, +0x217) is set, a point light (colour DAT_8c0e8044) at the middle of the two wings' places (or the one's),
   turned a quarter and moved by 5 in y and z, and flag 0x4000 on the model. Then the model (nodes +0x354, frame
   +0x144, motion the byte at +8), the hit lists (the wings' two objects unless +0xE is set, the body's), the
   ship's turn (+0x190, 0x100 a frame, round at 0x4000), the glows, the matrices at +0x3A8 (+0x3E8, +0x428 when
   the bytes +4, +5 are set) drawn as models 0x40001 (0x40008, 0x40009), and the four spark parts' draws */
void ship_draw(Uint8 *ship)
{
    Uint32 flags;
    Uint8 a;
    Uint8 b;
    Float v[3];
    Float out[3];

    flags = 1;
    njPushMatrixEx();
    njTranslate(0, *(Float *)(ship + 0x120), *(Float *)(ship + 0x124),
                *(Float *)(ship + 0x128) - (Float)((Sint32 *)DAT_8c1e7e90)[2]);
    njRotateX(0, 0x4000);
    njRotateY(0, *(Sint32 *)(ship + 0x130));
    njRotateX(0, *(Sint32 *)(ship + 0x12C));
    njRotateZ(0, *(Sint32 *)(ship + 0x134));
    njGetMatrix((Float (*)[16])(ship + 0x368));
    a = ship[0x1D7] & 0xF;
    b = ship[0x217] & 0xF;
    if (a != 0 || b != 0) {
        if (a == 0 || b == 0) {
            if (a == 0) {
                v[0] = *(Float *)(ship + 0x240);
                v[1] = *(Float *)(ship + 0x244);
                v[2] = *(Float *)(ship + 0x248);
            } else {
                v[0] = *(Float *)(ship + 0x200);
                v[1] = *(Float *)(ship + 0x204);
                v[2] = *(Float *)(ship + 0x208);
            }
        } else {
            v[0] = (*(Float *)(ship + 0x200) + *(Float *)(ship + 0x240)) * 0.5f;
            v[1] = (*(Float *)(ship + 0x204) + *(Float *)(ship + 0x244)) * 0.5f;
            v[2] = (*(Float *)(ship + 0x208) + *(Float *)(ship + 0x248)) * 0.5f;
        }
        calc_point_rot((NJS_POINT3 *)v, (NJS_POINT3 *)out);
        out[1] = out[1] - 5.0f;
        out[2] = out[2] + 5.0f;
        light_point(1, (NJS_POINT3 *)out, DAT_8c0e8044, 10.0f, 20.0f);
        flags |= 0x4000;
    }
    model_draw_nodes_motion(*(Float *)(ship + 0x144), flags, 0x40000, *(ModelNode **)(ship + 0x354), ship, ship[8]);
    if (ship[0xE] == 0) {
        if (ship[2] != 0) {
            hit_list_add(3, (HitObj *)(ship + 0x1D4));
        }
        if (ship[3] != 0) {
            hit_list_add(3, (HitObj *)(ship + 0x214));
        }
    }
    hit_list_add(3, (HitObj *)(ship + 0x194));
    *(Uint16 *)(ship + 0x190) = *(Uint16 *)(ship + 0x190) + 0x100;
    if (*(Uint16 *)(ship + 0x190) >= 0x4000) {
        *(Uint16 *)(ship + 0x190) = *(Uint16 *)(ship + 0x190) - 0x4000;
    }
    ship_glow_draw(ship, 0);
    ship_glow_draw(ship, 1);
    njPushMatrixEx();
    njSetMatrix(0, (Float (*)[16])(ship + 0x3A8));
    model_draw(3, 0x40001);
    if (ship[4] != 0) {
        njSetMatrix(0, (Float (*)[16])(ship + 0x3E8));
        model_draw(1, 0x40008);
    }
    if (ship[5] != 0) {
        njSetMatrix(0, (Float (*)[16])(ship + 0x428));
        model_draw(1, 0x40009);
    }
    stage2_part_b1_draw(ship);
    stage2_part_b0_draw(ship);
    stage2_part_a1_draw(ship);
    stage2_part_a0_draw(ship);
    njPopMatrixEx();
    njPopMatrixEx();
}

/* 8C0A23F0: the ship's trail: 24 points on each side (at +0x568 and +0x688, 12 bytes each), each a point of the
   table DAT_8c0e8050 calculated in the ship's place (+0x120, +0x124) turned by its angle (+0x130); the other side's
   is the same with x negated; from the second point on, each z is set to 1.0003 */
void ship_trail_calc(Uint8 *ship)
{
    NJS_POINT3 p;
    Uint8 i;

    njPushMatrixEx();
    njTranslate(0, *(Float *)(ship + 0x120), *(Float *)(ship + 0x124), 0.0f);
    njRotateZ(0, *(Sint32 *)(ship + 0x130));
    for (i = 0; i < 24; i++) {
        p.x = DAT_8c0e8050[i * 2];
        p.y = DAT_8c0e8050[i * 2 + 1];
        p.z = 0.0f;
        njCalcPointEx(&p, (NJS_POINT3 *)(ship + 0x568 + i * 12));
        p.x = -p.x;
        njCalcPointEx(&p, (NJS_POINT3 *)(ship + 0x688 + i * 12));
        if (i != 0) {
            *(Uint32 *)(ship + 0x570 + i * 12) = 0x3F8009D5;
            *(Uint32 *)(ship + 0x690 + i * 12) = 0x3F8009D5;
        }
    }
    njPopMatrixEx();
}

/* 8C0A2504: a spark from a side of the ship (0 left, else right) at the point of its trail that the side's byte at
   +0x184 names (+2, 12 bytes each): a debris there, flying at speed (fr4) in a direction near 0x9800 (left) or 0x6800
   (right), of kind 0x11 or 0x22 by the ship's flag byte for that side, and a piece; the byte then counts on, to 0 past 5 */
void ship_debris_emit(Float speed, Uint8 *ship, Uint32 side)
{
    Uint8 n;
    Uint32 kind;
    Uint32 flags;
    Sint32 base;
    Sint32 ang;
    NJS_POINT3 *pos;

    side &= 0xFF;
    n = ship[0x184 + side];
    if (side == 0) {
        base = 0x9800;
        if ((ship[0x1D6] & 1) != 0) {
            kind = 0x11;
        } else {
            kind = 0x22;
        }
        flags = 0;
    } else {
        base = 0x6800;
        if ((ship[0x216] & 1) != 0) {
            kind = 0x11;
        } else {
            kind = 0x22;
        }
        flags = 4;
    }
    pos = (NJS_POINT3 *)(ship + side * 0x120 + (n + 2) * 12 + 0x568);
    ang = base + (((Sint32)(rand16() & 0x1FFF)) - 0x1000);
    rand_f();
    debris_create_at(speed, kind, pos, ang);
    piece_spawn(flags, ship, pos, 0.25f, 20.0f);
    ship[0x184 + side] = ship[0x184 + side] + 1;
    if (ship[0x184 + side] > 5) {
        ship[0x184 + side] = 0;
    }
}



/* 8C0A2620: a spark from its side of the ship (side 0 left, else right) at point n of its trail (12 bytes each,
   from 8 on): an aimed bolt at the speed given in fr4, at angle 0xB000 (left) or 0x5000, its kind by the ship's
   flag byte for that side, and a piece there */
void ship_emit_one(Float speed, Uint8 *ship, Uint8 side, Sint32 n)
{
    Sint32 kind;
    Sint32 ang;
    Uint32 flags;
    NJS_POINT3 *pos;

    if (side == 0) {
        if ((ship[0x1D6] & 1) != 0) {
            kind = 0x11;
        } else {
            kind = 0x22;
        }
        ang = 0xB000;
        flags = 0;
    } else {
        if ((ship[0x216] & 1) != 0) {
            kind = 0x11;
        } else {
            kind = 0x22;
        }
        ang = 0x5000;
        flags = 4;
    }
    pos = (NJS_POINT3 *)(ship + side * 0x120 + (Uint8)(n + 8) * 12 + 0x568);
    bolt_aim_b(speed, kind, pos, ang);
    piece_spawn(flags, ship, pos, 0.25f, 20.0f);
}

/* 8C0A26CC: a sequence's draw (task ship_seq_update, work 8): while its state is 1 (the wait), a sprite of a random
   size (0.5 to 0.75) at the place of its trail point (side and n), moved nearer by the camera's distance word; the
   flags for the sprite are the side's colour (0x840000 on the right side) */
void ship_seq_draw(void *work)
{
    ShipSeq *w = work;
    NJS_POINT2 sc;
    Float v;
    Float *pt;
    Uint32 flags;

    if (w->state == 1) {
        v = rand_f() * 0.25f + 0.5f;
        sc.y = v;
        sc.x = v;
        njPushMatrixEx();
        pt = (Float *)((Uint8 *)w->ship + 0x5C8 + 0x120 * (Uint8)w->side + 12 * (Uint8)w->n);
        njTranslate(0, pt[0], pt[1], pt[2] - (Float)((Sint32 *)DAT_8c1e7e90)[2]);
        if ((Uint8)w->side == 0) {
            flags = 0x800000;
        } else {
            flags = 0x840000;
        }
        sprite_draw_here_z(1.0004f, flags, 0x10A02, &sc, 0);
        njPopMatrixEx();
    }
}

/* 8C0A27C0: a sequence's update: ends when its ship's task is dead or stage flag 2 is set. State 0 goes on to 1,
   which counts 65 steps, then 2 throws a spark (ship_emit_one, speed falling from 0.5, on every fourth step) and
   ends after step 17 */
void ship_seq_update(void *work)
{
    ShipSeq *w = work;
    Uint8 c;

    if (w->ship[-0x17] != 0) {
        task_end(w);
        return;
    }
    if ((((Uint8 *)&stage_state_q)[0x2C] & 2) != 0) {
        task_end(w);
        return;
    }
    if (w->state == 0) {
        w->count = 0;
        w->state = 1;
    }
    if (w->state == 1) {
        c = w->count + 1;
        w->count = c;
        if (c > 64) {
            w->count = 0;
            w->state = w->state + 1;
        }
    } else if (w->state == 2) {
        c = w->count;
        if ((c & 3) == 0) {
            ship_emit_one((Float)(c >> 2) * -0.04f + 0.5f, w->ship, w->side, w->n);
        }
        w->count = c + 1;
        if (c > 16) {
            task_end(w);
        }
    }
}

/* 8C0A288C: makes a sequence (task ship_seq_update, draw ship_seq_draw, work 8, list 4) for ship, its side and n */
void ship_seq_create(Uint8 *ship, Sint32 side, Sint32 n)
{
    ShipSeq *w;

    w = task_create(ship_seq_update, ship_seq_draw, 8, 4);
    if (w != 0) {
        w->ship = ship;
        w->side = side;
        w->n = n;
        w->state = 0;
    }
}

/* 8C0A28D0: a burst of 7 flashes at point n of the table DAT_8c0e8110 (its place in the ship's, +0x120 and +0x124):
   each flash's velocity is a random sideways step (+-0.15 to 0.25, alternating) and a step down, with a random
   spin, and an angle from rand16 */
void ship_flash_burst(Uint8 *ship, Uint32 n)
{
    NJS_POINT3 vel;
    NJS_POINT3 pos;
    Uint8 i;
    Float fv;
    Float fr;
    Sint32 ang;
    Sint32 spin;

    njPushMatrixEx();
    njTranslate(0, *(Float *)(ship + 0x120), *(Float *)(ship + 0x124), 0.0f);
    njCalcPointEx(&DAT_8c0e8110[(Uint8)n], &pos);
    njPopMatrixEx();
    for (i = 0; i < 7; i++) {
        fv = (Float)i * -0.125f - 0.225f;
        fr = rand_f();
        if ((i & 1) == 0) {
            vel.x = fr * 0.1f - 0.15f;
        } else {
            vel.x = fr * 0.1f + 0.15f;
        }
        vel.y = rand_f() * 0.075f + fv;
        vel.z = 0.0f;
        ang = rand16();
        spin = (Sint32)(Uint8)rand16() - 128;
        flash_create(0, &pos, &vel, ang, spin, 0, 0, 0.0f, 0.975f, 1.5f);
    }
}

/* 8C0A2A14: one of a ship's two spark parts (the block at work + 0x14; part k = 0 left, 1 right): in state 1 it
   counts on a step; in state 2 it moves (its velocity, pos += vel, and its spins), throws a bullet from its place
   every other count, and once its count passes a random 90 to 153 it goes on to state 3 with a burst of 8 bullets
   and a sound; then it counts on */
void ship_part_a_update(Uint8 *work, Uint8 k)
{
    FxPart *p;
    Uint8 st;
    Uint32 a;
    Uint32 b;

    p = (FxPart *)(work + 0x14);
    st = p->state[k];
    if (st == 1) {
        p->state[k] = st + 1;
    } else if (st == 2) {
        if (k == 0) {
            p->vel[k].x = p->vel[k].x - 0.0075f;
        } else {
            p->vel[k].x = p->vel[k].x + 0.0075f;
        }
        p->vel[k].y = p->vel[k].y - 0.005f;
        p->vel[k].z = p->vel[k].z + 0.0025f;
        p->pos[k].x = p->vel[k].x + p->pos[k].x;
        p->pos[k].y = p->vel[k].y + p->pos[k].y;
        p->pos[k].z = p->vel[k].z + p->pos[k].z;
        if (k == 0) {
            p->spin[k][2] = p->spin[k][2] + 0x20;
            p->spin[k][1] = p->spin[k][1] + 0x40;
            p->spin[k][0] = p->spin[k][0] + 0x80;
        } else {
            p->spin[k][2] = p->spin[k][2] - 0x20;
            p->spin[k][1] = p->spin[k][1] - 0x40;
            p->spin[k][0] = p->spin[k][0] - 0x80;
        }
        if ((p->count[k] & 1) == 0) {
            a = rand16();
            b = rand16();
            bullet_create(0xA2, &p->bullet[k], 0, a, (Sint32)((b & 0x1FF) - 0x100), 0.0f, 0.95f, 1.0f);
        }
        a = rand16();
        if (((a & 0x3F) + 0x5A) < p->count[k]) {
            p->state[k] = p->state[k] + 1;
            bullet_burst_b(&p->burst[k], 0, 8, 2.0f, 0.8f);
            snd_shot_play(&p->burst[k], 0x117);
        }
        p->count[k] = p->count[k] + 1;
    }
}

/* 8C0A2C18: the other of a ship's two spark parts (the block at work + 0x94): as ship_part_a_update, with smaller
   steps, bigger bullets (size 1.25) and sound 0x116 */
void ship_part_b_update(Uint8 *work, Uint8 k)
{
    FxPart *p;
    Uint8 st;
    Uint32 a;
    Uint32 b;

    p = (FxPart *)(work + 0x94);
    st = p->state[k];
    if (st == 1) {
        p->state[k] = st + 1;
    } else if (st == 2) {
        if (k == 0) {
            p->vel[k].x = p->vel[k].x - 0.0035f;
        } else {
            p->vel[k].x = p->vel[k].x + 0.0035f;
        }
        p->vel[k].y = p->vel[k].y - 0.005f;
        p->vel[k].z = p->vel[k].z + 0.0025f;
        p->pos[k].x = p->vel[k].x + p->pos[k].x;
        p->pos[k].y = p->vel[k].y + p->pos[k].y;
        p->pos[k].z = p->vel[k].z + p->pos[k].z;
        if (k == 0) {
            p->spin[k][2] = p->spin[k][2] + 0x10;
            p->spin[k][1] = p->spin[k][1] + 0x40;
            p->spin[k][0] = p->spin[k][0] + 0x40;
        } else {
            p->spin[k][2] = p->spin[k][2] - 0x10;
            p->spin[k][1] = p->spin[k][1] - 0x40;
            p->spin[k][0] = p->spin[k][0] - 0x40;
        }
        if ((p->count[k] & 1) == 0) {
            a = rand16();
            b = rand16();
            bullet_create(0xA2, &p->bullet[k], 0, a, (Sint32)((b & 0x1FF) - 0x100), 0.0f, 0.95f, 1.25f);
        }
        a = rand16();
        if (((a & 0x3F) + 0x5A) < p->count[k]) {
            p->state[k] = p->state[k] + 1;
            bullet_burst_b(&p->burst[k], 0, 8, 2.0f, 0.8f);
            snd_shot_play(&p->burst[k], 0x116);
        }
        p->count[k] = p->count[k] + 1;
    }
}
