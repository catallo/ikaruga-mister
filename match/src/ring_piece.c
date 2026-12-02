/* ring_piece.c: the pieces of a ring of twelve (ring_piece.h): a piece's task, its draw, its update and its steps, its place
   on its ring, its make, and the ring of twelve that makes its pieces and ends with them. */
#include "sdk.h"
#include "task.h"
#include "body.h"
#include "motion.h"
#include "camera.h"
#include "collide.h"
#include "obj_draw.h"
#include "bolt.h"
#include "bullet.h"
#include "follow_fx.h"
#include "spray.h"
#include "sound.h"
#include "stage_bar.h"
#include "ring_piece.h"
#include "game.h"

extern Float rand_f(void);                      /* 8C07954C: -1 to 1 */
extern Uint32 rand16(void);                     /* 8C079530 */
extern NJS_POINT3 DAT_8c0f78ec;                 /* 8C0F78EC: the point a piece's update turns and places its follow at */
extern Uint8 DAT_8c0f7900[];                    /* 8C0F7900: a piece's part spec */
extern Uint8 DAT_8c0f7908[];                    /* 8C0F7908: the part spec's second word */

/* 8C0C2D30: a piece's draw: its matrix (its place, its z less the camera's distance, its x angle a half turn more than
   its own, then its y and z angles), its model at its size with its mode (the visible answer kept), the model again
   with the team's flag, and its hit object in the list while it is not visible */
void ring_piece_draw(void *work)
{
    RingPiece *p = work;

    njPushMatrixEx();
    njTranslate(0, p->x, p->y, p->z - (Float)DAT_8c1e7e90->dist);
    njRotateX(0, p->rot_x + 0x4000);
    njRotateY(0, p->rot_y);
    njRotateZ(0, p->rot_z);
    p->visible = (Uint8)obj_model_draw_motion(p->size, 0x8000001, 0x20001, (DrawObj *)p->hit, p->mode);
    model_draw((p->hit[2] & 2) ? 0x10000 : 0, 0x20002);
    if (p->visible == 0) {
        hit_list_add(3, (HitObj *)p->hit);
    }
    njPopMatrixEx();
}

/* 8C0C2E14: a piece's update: its stage event; with its hit points out it bursts (kill_fx, flying up, and a piece in
   mode 1 throws two bullets as it goes) and ends with its sound; else its step (+0x8C), and, while the step gives 0,
   its motion, its place and its angles, and a follow where its draw is due */
void ring_piece_update(void *work)
{
    RingPiece *p = work;

    stage_bar_set(p->hit);
    if (((HitObj *)p->hit)->hp == 0) {
        p->prev_y -= 0.5f;
        kill_fx(0xC2, p->hit, (NJS_POINT3 *)&p->x, (Uint32)&p->prev_x, 2.0f, 7);
        if (p->mode == 1) {
            Float fx = p->prev_x;
            Float fy = p->prev_y;
            Float spd;
            Uint32 r1, r2;

            p->x -= 5.0f;
            p->prev_x = fx + rand_f() * 0.125f;
            p->prev_y = fy + rand_f() * 0.25f;
            spd = rand_f() * 0.25f + 1.75f;
            r1 = rand16();
            r2 = rand16();
            bullet_create(0x82, (NJS_POINT3 *)&p->x, (NJS_POINT3 *)&p->prev_x, r1, (Sint32)((r2 & 0x1FF) - 0x100),
                          0.0f, 0.95f, spd);
            p->x += 10.0f;
            p->prev_x = fx + rand_f() * 0.125f;
            p->prev_y = fy + rand_f() * 0.25f;
            spd = rand_f() * 0.25f + 1.75f;
            r1 = rand16();
            r2 = rand16();
            bullet_create(0x82, (NJS_POINT3 *)&p->x, (NJS_POINT3 *)&p->prev_x, r1, (Sint32)((r2 & 0x1FF) - 0x100),
                          0.0f, 0.95f, spd);
        }
        snd_shot_play((NJS_POINT3 *)&p->x, 12);
        task_end(p);
    } else {
        if (p->step(p) == 0) {
            Float unset;                        /* the follow's scale: a stack word the game never sets */
            Sint32 kind;

            motion_step(p->state, 0x20001, p->mode, &p->size, p->scale);
            njPushMatrixEx();
            {
                NJS_POINT3 v = DAT_8c0f78ec;

                njTranslate(0, p->x, p->y, 0.0f);
                njRotateZ(0, p->rot_y);
                njCalcPointEx(&v, &p->follow_at);
                njTranslate(0, rand_f(), 0.0f, 0.0f);
                njCalcPointEx(&v, &p->at);
            }
            njPopMatrixEx();
            if (p->draw_done != 0) {
                kind = (p->hit[2] & 1) ? 7 : 4;
                follow_create(0, (kind << 16) | 0x1800000, p, (Float *)&p->follow_at, &unset, p->rot_y);
                p->draw_done = 0;
            }
        } else {
            task_end(p);
        }
    }
}

/* 8C0C3114: a piece's task: its work (0x94 bytes, and extra more) on list 3, with the piece's draw and update, its part
   made from the owner (part_make, 8C0F7900 and 8C0F7908); its spin at +0x94, its state 1, its mode 0, its scale 1 */
RingPiece *ring_piece_task_make(void *owner, Sint32 extra)
{
    RingPiece *p = task_create(ring_piece_update, ring_piece_draw, extra + 0x94, 3);

    if (p != 0) {
        part_make((Uint8 *)p, (Sint32 *)owner, 10, (Sint32)DAT_8c0f7900, (Sint32)DAT_8c0f7908);
        p->phase = 0;
        p->draw_done = 0;
        p->mode = 0;
        p->state = 1;
        p->size = 0.0f;
        p->scale = 1.0f;
        p->spin = (PieceSpin *)((Uint8 *)p + 0x94);
    }
    return p;
}

/* 8C0C31A0: a piece's place on its ring: x = radius * sin(angle), y = radius * cos(angle), from its spin */
void ring_piece_place(RingPiece *p)
{
    PieceSpin *s = p->spin;
    Float sn = njSin(s->angle);

    p->x = s->radius * sn;
    p->y = s->radius * njCos(s->angle);
}

/* 8C0C31E4: a piece's step, run by its update while it is alive: its spin winds up (phase 0: state 2 at 0x2000, z from
   40 down with its sine), turns on (1), waits 120 frames (2), then spins out (3: radius from its sine, and 1 when done).
   Then its place and angles, its place's change (kept in prev_x, prev_y), and in phase 2 a bolt every fifth frame, with
   its draw due */
Sint32 ring_piece_step(void *work)
{
    RingPiece *p = work;
    PieceSpin *s = p->spin;

    if (p->phase == 0) {
        s->count += 0x100;
        if (s->count == 0x2000) {
            p->state = 2;
        }
        if (s->count > 0x3000) {
            s->turn += 0x400;
        }
        if (s->count < 0x4000) {
            p->z = (1.0f - njSin(s->count)) * 40.0f;
        } else {
            p->z = 0.0f;
            p->phase++;
        }
    } else if (p->phase == 1) {
        if (s->turn < 0x8000) {
            s->turn += 0x400;
        } else {
            p->state = 0;
            s->count = 0;
            p->phase++;
        }
    } else if (p->phase == 2) {
        Sint32 c = s->count;

        s->count = c + 1;
        if (c == 0x78) {
            s->count = 0;
            p->phase++;
        }
    } else if (p->phase == 3) {
        s->count += 0x100;
        if (s->count < 0x1000) {
            s->turn -= 0x400;
        }
        if (s->count > 0x3FFF) {
            return 1;
        }
        s->radius = njSin(s->count) * 30.0f + 25.0f;
    }

    p->prev_x = p->x;
    p->prev_y = p->y;
    s->angle += 0x200;
    ring_piece_place(p);
    p->rot_y = -(s->angle + s->turn);
    p->prev_x = p->x - p->prev_x;
    p->prev_y = p->y - p->prev_y;
    if (p->phase == 2) {
        Uint16 t = s->timer;

        s->timer = t + 1;
        if (t % 5 == 0) {
            bolt_aim_b(0.5f, (p->hit[2] & 1) ? 0x11 : 0x22, &p->at, p->rot_y);
            p->size = 0.0f;
            p->draw_done = 1;
        }
    }
    return 0;
}

/* 8C0C33D0: a piece of a ring, its owner given (its team at +0x39), at an angle (0x10000 a turn): its task (0x18 extra),
   its step (8C0C31E4), its spin (the owner's team, the angle, turn 0x4000, radius 25, count 0), its place, its mode 1, its
   size (motion_last 0x20001), its state 0 */
RingPiece *ring_piece_make(Uint8 *owner, Sint32 angle)
{
    RingPiece *p = ring_piece_task_make(owner, 0x18);
    PieceSpin *s;

    if (p != 0) {
        p->step = ring_piece_step;
        p->prev_x = 0.0f;
        p->prev_y = 0.0f;
        p->unk_18 = 0.0f;
        s = p->spin;
        s->timer = 0;
        s->angle = angle;
        s->turn = 0x4000;
        s->count = 0;
        s->team = owner[0x39];
        s->radius = 25.0f;
        ring_piece_place(p);
        p->mode = 1;
        p->size = motion_last(0x20001, 1);
        p->state = 0;
    }
    return p;
}

/* 8C0C3470: a ring of twelve's update: a piece whose task has ended (its dying byte) leaves its slot and the count goes
   down; with no piece left, the ring ends */
void ring12_update(void *work)
{
    Ring12 *r = work;
    Uint8 n = 0;

    do {
        RingPiece *p = r->piece[n];

        if (p != 0 && U8(((Task *)p - 1)->dying) != 0) {
            r->count--;
            r->piece[n] = 0;
        }
        n++;
    } while (n < 12);
    if (r->count == 0) {
        task_end(r);
    }
}

/* 8C0C34C8: makes a ring of twelve (task ring12_update, list 3, work 0x34): twelve pieces of the owner's team, a
   twelfth of a turn apart from angle 0; its count 12 */
Ring12 *ring12_make(Uint8 *owner)
{
    Ring12 *r = task_create(ring12_update, 0, 0x34, 3);

    if (r != 0) {
        Sint32 angle = 0;
        Uint8 n = 0;

        do {
            r->piece[n] = ring_piece_make(owner, angle);
            angle += 0x1555;
            n++;
        } while (n < 12);
        r->count = 12;
    }
    return r;
}

/* 8C0C3538: a piece's shot step (its spin is a PieceShot): it waits for 30 frames (its y speed up 0.05 a frame), fires a
   bolt every fourth frame from frame 4 on, and at 60 frames its spin is zeroed and it moves on (phase 2: its turn about x
   quickens and its z speeds up, until it is hit: visible, then 1). Its place moves by its change each frame */
Sint32 ring_piece_shoot(void *work)
{
    RingPiece *p = work;
    PieceShot *s = (PieceShot *)p->spin;

    if (p->phase == 2) {
        if (p->visible != 0) {
            return 1;
        }
        if (s->speed < 0x300) {
            s->speed += 0x80;
        }
        if (s->vel < 0.1f) {
            s->vel += 0.025f;
        }
        if (p->rot_x > -0x7800) {
            p->rot_x -= s->speed;
        }
        p->z += s->vel;
        p->prev_y += 0.025f;
    } else if (p->phase < 2) {
        Uint16 t = s->timer;

        if (p->phase == 0) {
            if (t == 0x1e) {
                p->phase++;
            }
            p->prev_y += 0.05f;
        }
        if (t > 3 && (t & 3) == 0) {
            Float vel[3];

            vel[0] = p->prev_x;
            vel[1] = rand_f() * 0.125f + (p->prev_y * 0.25f - 0.875f);
            vel[2] = p->unk_18;
            bolt_fire((p->hit[2] & 1) ? 0x11 : 0x22, (NJS_POINT3 *)&p->at, vel, (Sint32)p->rot_y);
            p->draw_done = 1;
            p->mode = 1;
            p->size = 0.0f;
        }
        s->timer = t + 1;
        if (t == 0x3c) {
            p->mode = 0;
            p->size = 0.0f;
            s->speed = 0;
            s->vel = 0.0f;
            p->phase++;
        }
    }
    p->x += p->prev_x;
    p->y += p->prev_y;
    return 0;
}
