/* spoke.c: the spokes (spoke.h). spoke_make takes its spec (16 words) and makes twenty-four parts in twelve rows of two
   (part_b_make), each turning round two orbits from its place; a part waits on the controller (spoke_ctl_make, which
   counts its parts left and ends after its timer), then flies out. When the controller's parts have all gone, the
   controller aims at the ship and spawns pods (pod_spawn) from its record. */
#include "sdk.h"
#include "task.h"
#include "part.h"
#include "aim.h"
#include "player_update.h"
#include "ikmath.h"
#include "obj_draw.h"
#include "collide.h"
#include "sprite.h"
#include "body.h"
#include "spoke.h"
#include "game.h"
#include "bolt.h"
#include "follow_fx.h"
#include "spin_fx.h"
#include "seeker.h"
#include "piece_fx.h"
#include "spray.h"
#include "motion.h"
#include "sound.h"
#include "stage_bar.h"

#define SPOKE_FRAME (*(Float *)0x8C200DF4)      /* DAT_8c200df4: the frame's time */

void pod_spawn(void *rec);                          /* 8C094DD4: a pod from a stage record (0x40 bytes) */
extern unsigned short rand16(void);   /* 8C079530 (rand.c) */
extern Float rand_f(void);                          /* 8C07954C: -1 to 1 */
extern NJS_POINT3 DAT_8c0f2f24;                     /* 8C0F2F24: the first offset of an arm's draw */
extern NJS_POINT3 DAT_8c0f2f30;                     /* 8C0F2F30: the second */
extern HitPart DAT_8c0f2fc4[];                      /* 8C0F2FC4: the table part_make takes for an arm */
extern NJS_POINT3 DAT_8c0f2f3c[4];                  /* 8C0F2F3C: four points of an arm, taken through its matrix */
extern Float DAT_8c0f2f6c[2];                       /* 8C0F2F6C: the scale pair of a flash follow */

/* 8C0B258C: an arm's draw: its model (obj_model_draw_motion, its frame and motion) at its place, turned a half turn about X
   and then its angles about Y and Z; unless culled, it is in side 3's hit list. Then two flash sprites, each at a matrix
   of its own: the first at DAT_8c0f2f24 turned -0x800 about Y (its matrix kept), the second at DAT_8c0f2f30 turned 0x800.
   A flash is drawn when its size is above 0: the size, a random 12.5% more or less, and the low byte of draw_color_a set
   to the arm's byte for it; its flags 0x21000000 with the team's bit (0x840000 or 0x8D0000) and the sprite at depth 1.001. */
void spoke_arm_draw(void *work)
{
    SpokeArmWork *a = work;
    NJS_POINT3 va;
    NJS_POINT3 vb;
    NJS_POINT2 sc;
    Uint32 flags;

    njPushMatrixEx();
    njTranslate(0, a->p.pos.x, a->p.pos.y, a->p.pos.z - (Float)DAT_8c1e7e90->dist);
    njRotateX(0, 0x4000);
    njRotateY(0, a->p.rot_y);
    njRotateZ(0, a->p.rot_z);
    a->p.culled = obj_model_draw_motion(a->frame, 0x8000001, 0x20000, (DrawObj *)&a->p.hit, a->motion);
    if (a->p.culled == 0) {
        hit_list_add(3, &a->p.hit);
    }
    va = DAT_8c0f2f24;
    vb = DAT_8c0f2f30;
    if ((a->p.hit.team & 1) == 0) {
        flags = 0x21840000;
    } else {
        flags = 0x218d0000;
    }
    njPushMatrixEx();
    njTranslateEx((NJS_VECTOR *)&va);
    njRotateY(0, -0x800);
    njGetMatrix(&a->mat_a);
    if (a->size_a > 0.0f) {
        sc.x = sc.y = a->size_a * (rand_f() * 0.125f + 1.0f);
        ((Uint8 *)&draw_color_a)[3] = a->sprite_a;
        sprite_draw_here_z(1.001f, flags | 0x20000000, 0x10A02, &sc, 0);
    }
    njPopMatrixEx();
    njPushMatrixEx();
    njTranslateEx((NJS_VECTOR *)&vb);
    njRotateY(0, 0x800);
    njGetMatrix(&a->mat_b);
    if (a->size_b > 0.0f) {
        sc.x = sc.y = a->size_b * (rand_f() * 0.125f + 1.0f);
        ((Uint8 *)&draw_color_a)[3] = a->sprite_b;
        sprite_draw_here_z(1.001f, flags | 0x20000000, 0x10A02, &sc, 0);
    }
    njPopMatrixEx();
    njPopMatrixEx();
}

/* 8C0B27DC: an arm's update. Its stage event (stage_bar_set); with its hit points out: its kill burst (kill_fx_b), sound
   13 and it ends. Else its step (not 0 ends it), and its four points taken through its place, a random 0.25 x offset and
   its angle. Then by unk_74 (0, 1, 2) the motion it plays (motion 1 to 4, each waiting for the last to end, unk_6b): 0 holds
   or steps down (2 and 4 go back one and show their last frame), 1 fires a bolt and a follow at its first or second point
   once, on the odd counter (state 2), 2 (on odd frames) spins its two flashes up while they are called for (+0x6C, +0x6D)
   and ends with seekers and pieces from its points (state 4). Last, the motion is stepped by 0.5 a frame. */
void spoke_arm_update(void *work)
{
    SpokeArmWork *a = work;
    Float loc[2];
    NJS_POINT3 *pt;
    Sint32 ax, ay, n, ang;
    Uint32 flags;

    stage_bar_set(&a->p.hit);
    if (a->p.hit.hp == 0) {
        kill_fx_b(0, (Uint8 *)&a->p.hit, &a->p.pos, &a->p.vel, 0.575f, 20);
        snd_shot_play(&a->p.pos, 13);
        task_end(a);
        return;
    }
    if (a->step(a) != 0) {
        task_end(a);
        return;
    }
    njPushMatrixEx();
    njTranslateEx((NJS_VECTOR *)&a->p.pos);
    njTranslate(0, rand_f() * 0.25f, 0.0f, 0.0f);
    njRotateZ(0, a->p.rot_y);
    njCalcPointEx(&DAT_8c0f2f3c[0], &a->pts[0]);
    njCalcPointEx(&DAT_8c0f2f3c[1], &a->pts[1]);
    njCalcPointEx(&DAT_8c0f2f3c[2], &a->pts[2]);
    njCalcPointEx(&DAT_8c0f2f3c[3], &a->pts[3]);
    njPopMatrixEx();
    if (a->unk_74 == 0) {
        if (a->motion != 0) {
            if (a->motion == 2 || a->motion == 4) {
                a->motion--;
                a->frame = motion_last(0x20000, a->motion);
                a->flags = 2;
            } else if (a->unk_6b != 0) {
                a->motion = 0;
                a->frame = 0.0f;
                a->flags = 1;
            }
        }
    } else if (a->unk_74 == 1) {
        if (a->motion == 2) {
            if ((a->unk_75 & 1) == 0) {
                loc[0] = DAT_8c0f2f6c[0];
                loc[1] = DAT_8c0f2f6c[1];
                pt = &a->pts[(a->unk_75 & 2) >> 1];
                bolt_aim_c(1.75f, (a->p.hit.team & 1) == 0 ? 0x22 : 0x11, pt, a->p.rot_y);
                follow_create(0, ((a->p.hit.team & 1) == 0 ? 4 : 7) << 16 | 0x1800000, a, (Float *)pt, loc, a->p.rot_y);
            }
            a->unk_75++;
        } else if (a->motion == 1) {
            if (a->unk_6b != 0) {
                a->unk_75 = 0;
                a->motion = 2;
                a->frame = 0.0f;
                a->flags = 1;
            }
        } else {
            a->motion = 1;
            a->frame = 0.0f;
            a->flags = 0;
        }
    } else if (a->unk_74 == 2) {
        if ((g_frame_run & 1) != 0 && (a->unk_6c[0] != 0 || a->unk_6c[1] != 0)) {
            flags = 0;
            if ((a->p.hit.team & 2) != 0) {
                flags |= 2;
            }
            ax = (rand16() & 0x1FFF) - 0x1000;
            ay = (rand16() & 0x1FFF) + 0x7000;
            if (a->left > 1) {
                if (a->unk_6c[2] != 0) {
                    a->unk_6c[2] = 0;
                }
                if (a->unk_6c[3] != 0) {
                    a->unk_6c[3] = 0;
                }
            }
            if (a->unk_6c[0] != 0 && a->unk_6c[2] == 0) {
                spin_create(flags, 8.25f, 0.014f, 0.045f, a, &a->unk_6c[2], a->mat_a, ax, ay);
                a->size_a = a->size_a + 0.05f;
                if (a->sprite_a != 255) {
                    a->sprite_a = a->sprite_a + 15;
                }
            }
            if (a->unk_6c[1] != 0 && a->unk_6c[3] == 0) {
                spin_create(flags, 8.25f, 0.014f, 0.045f, a, &a->unk_6c[3], a->mat_b, ax, ay);
                a->size_b = a->size_b + 0.05f;
                if (a->sprite_b != 255) {
                    a->sprite_b = a->sprite_b + 15;
                }
            }
        }
        if (a->motion == 4) {
            if (a->left != 0) {
                if ((a->unk_75 & 0x1F) == 0) {
                    if ((a->unk_75 & 0x20) == 0) {
                        a->unk_6c[3] = 1;
                        a->size_b = 0.0f;
                        a->sprite_b = 0;
                        ang = a->p.rot_y + 0x800;
                    } else {
                        a->unk_6c[2] = 1;
                        a->size_a = 0.0f;
                        a->sprite_a = 0;
                        ang = a->p.rot_y - 0x800;
                    }
                    pt = &a->pts[(a->unk_75 & 0x20) == 0 ? 3 : 2];
                    seeker_create_a(1.0f, (a->p.hit.team & 1) == 0, pt, ang);
                    loc[0] = 0.75f;
                    loc[1] = 0.75f;
                    piece_create(0.0f, (a->p.hit.team & 1) == 0 ? 4 : 0, a, pt, loc, a->p.rot_y);
                    a->left = a->left - 1;
                }
                a->unk_75++;
            }
        } else if (a->motion == 3) {
            if (16.0f <= a->frame) {
                a->unk_6c[1] = 1;
            }
            if (32.0f <= a->frame) {
                a->unk_6c[0] = 1;
            }
            if (a->unk_6b != 0) {
                a->unk_75 = 0xF0;
                a->motion = 4;
                a->frame = 0.0f;
                a->flags = 1;
            }
        } else {
            a->motion = 3;
            a->frame = 0.0f;
            a->flags = 0;
        }
    }
    a->unk_6b = motion_step(a->flags, 0x20000, a->motion, &a->frame, 0.5f);
}

/* 8C0B2DD8: makes an arm (task spoke_arm_draw, the update FUN_8c0b27dc, list 3, work room + 0x13C): its part by part_make
   from the spec (speed 20, the table DAT_8c0f2fc4), state 0, its speed 0, its flash sizes 0, flags 1, its extra (the
   room past the work) set up by spoke_arm_spec_make. Returns the arm, 0 with no task */
SpokeArmWork *spoke_arm_make(Sint32 *spec, Uint32 room)
{
    SpokeArmWork *a = task_create(spoke_arm_update, (void (*)(void *))spoke_arm_draw, room + 0x13C, 3);

    if (a != 0) {
        a->state = 0;
        part_make((Uint8 *)a, spec, 20, (Sint32)DAT_8c0f2fc4, (Sint32)DAT_8c0f2fc4);
        a->p.vel.z = 0.0f;
        a->p.vel.y = 0.0f;
        a->p.vel.x = 0.0f;
        a->unk_6c[1] = 0;
        a->unk_6c[0] = 0;
        a->size_b = 0.0f;
        a->size_a = 0.0f;
        a->sprite_b = 0;
        a->sprite_a = 0;
        a->unk_6c[3] = 0;
        a->unk_6c[2] = 0;
        a->flags = 1;
        a->unk_6b = 0;
        a->motion = 0;
        a->frame = 0.0f;
        a->unk_74 = 0;
        a->unk_75 = 0;
        a->extra = (SpokeArmExtra *)((Uint8 *)a + 0x13C);
    }
    return a;
}

/* 8C0B2EA8: an arm's step (its update calls it: state at +0x68). State 0 waits until its height is under -15, then
   unk_74 = 1 and state 1. State 1 raises its y speed by 0.0125 a frame until it is over 0.7, then state 2. State 2 pushes
   it in x: on side 0 it goes to -x (speed cut by the extra's step, down to -0.25), else to +x (up to 0.25), until its x is
   past 17.5 (-17.5 on side 0): then its speeds are 0, unk_74 = 0 and state 3. Its y speed falls 0.005 a frame over 0.025
   in state 2. State 3 cuts its y speed by 0.025 down to -0.75, and ends (returns 1) once it is culled. Otherwise its place
   goes on by its speed (returns 0). States above 3 only move it. */
Sint32 spoke_arm_state(void *work)
{
    SpokeArmWork *a = work;
    SpokeArmExtra *e = a->extra;

    if (a->state == 0) {
        if (a->p.pos.y < -15.0f) {
            a->unk_74 = 1;
            a->state++;
        }
    } else if (a->state == 1) {
        a->p.vel.y = a->p.vel.y + 0.0125f;
        if (a->p.vel.y > 0.7f) {
            a->state++;
        }
    } else if (a->state == 2) {
        if (e->side == 0) {
            if (a->p.pos.x < -17.5f) {
                a->p.vel.x = 0.0f;
                a->p.vel.y = 0.0f;
                a->unk_74 = 0;
                a->state++;
            } else if (a->p.vel.x > -0.25f) {
                a->p.vel.x = a->p.vel.x - e->step;
                if (a->p.vel.x < -0.25f) {
                    a->p.vel.x = -0.25f;
                }
            }
        } else {
            if (a->p.pos.x > 17.5f) {
                a->p.vel.x = 0.0f;
                a->p.vel.y = 0.0f;
                a->unk_74 = 0;
                a->state++;
            } else if (a->p.vel.x < 0.25f) {
                a->p.vel.x = a->p.vel.x + e->step;
                if (a->p.vel.x > 0.25f) {
                    a->p.vel.x = 0.25f;
                }
            }
        }
        if (a->p.vel.y > 0.025f) {
            a->p.vel.y = a->p.vel.y - 0.005f;
        }
    } else if (a->state == 3) {
        if (a->p.vel.y > -0.75f) {
            a->p.vel.y = a->p.vel.y - 0.025f;
        }
        if (a->p.culled != 0) {
            return 1;
        }
    }
    a->p.pos.x = a->p.pos.x + a->p.vel.x;
    a->p.pos.y = a->p.pos.y + a->p.vel.y;
    return 0;
}

/* 8C0B3040: makes an arm from a spec (0x40 bytes: its speed y at +0x18, the extra's float at +0x1C, its side at +0x39):
   spoke_arm_make with room 8, its step spoke_arm_state, its speed (0, the spec's, 0), and its extra (side, 0, the float).
   Returns the arm, 0 with no task */
SpokeArmWork *spoke_arm_spec_make(Sint32 *spec)
{
    SpokeArmWork *a = spoke_arm_make(spec, 8);

    if (a != 0) {
        a->step = spoke_arm_state;
        a->p.vel.x = 0.0f;
        a->p.vel.y = *(Float *)((Uint8 *)spec + 0x18);
        a->p.vel.z = 0.0f;
        a->extra->unk_02 = 0;
        a->extra->side = *((Uint8 *)spec + 0x39);
        a->extra->step = *(Float *)((Uint8 *)spec + 0x1C);
    }
    return a;
}

/* 8C0B30A4: the controller's update (list 3, work 0x48). Mode 0 waits; once its timer is under 0x78 and no part is
   left, it aims (at the origin, the ship nearer) and sets its record: a speed of 12.5 (-12.5 when that ship's +0x60 is
   above 0) with the drop and the spin for that side. Mode 1 spawns a pod each 20 frames, three times, then mode 2 turns
   the record (speed, spin and drop negated, the side flipped) and goes back to mode 1. It ends when its timer is below
   0, else the timer counts down a frame. */
void spoke_ctl_update(SpokeCtl *w)
{
    Float origin[3];
    Sint32 idx;
    Sint16 sub;

    origin[0] = 0.0f;
    origin[1] = 0.0f;
    origin[2] = 0.0f;
    if (w->mode == 0) {
        if (w->timer < 0) {
            task_end(w);
            return;
        }
        if (w->left == 0 && w->timer > 0x78) {
            idx = aim_player_index(origin);
            if (*(Float *)((Uint8 *)ships_q[idx & 0xff] + 0x60) <= 0.0f) {
                w->rec_speed = 12.5f;
                w->rec_f = 0.25f;
                w->rec_i = -0.01f;
            } else {
                w->rec_speed = -12.5f;
                w->rec_f = -0.25f;
                w->rec_i = 0.01f;
            }
            w->mode++;
        }
    } else if (w->mode == 1) {
        sub = w->sub;
        w->sub = sub + 1;
        if (sub == 0x14) {
            pod_spawn(&w->rec_speed);
            w->count++;
            if (w->count == 3) {
                w->mode++;
            }
            w->sub = 0;
        }
    } else if (w->mode == 2) {
        if (w->timer < 0x78) {
            task_end(w);
            return;
        }
        w->rec_speed = -w->rec_speed;
        w->rec_f = -w->rec_f;
        w->rec_i = -w->rec_i;
        w->flip ^= 1;
        w->sub = 0;
        w->count = 0;
        w->mode = 1;
    }
    w->timer = w->timer - 1;
}

/* 8C0B31FC: makes a controller (spoke_ctl_update, list 3, work 0x48) with its parts left and its timer; its record
   set as the spokes start from it */
SpokeCtl *spoke_ctl_make(Uint8 left, Sint16 timer)
{
    SpokeCtl *w = task_create((void (*)(void *))spoke_ctl_update, 0, 0x48, 3);

    if (w != 0) {
        w->mode = 0;
        w->sub = 0;
        w->count = 0;
        w->timer = timer;
        w->left = left;
        w->rec_drop = 42.5f;
        w->rec_c[0] = 0.0f;
        w->rec_c[1] = 0.0f;
        w->rec_turn = 0x8000;
        w->rec_e = 0;
        w->rec_g = -0.4f;
        w->rec_h = 0.0f;
        w->rec_j[0] = 0.0f;
        w->rec_j[1] = 0.0f;
        w->rec_j[2] = 0.0f;
        w->rec_j[3] = 0.0f;
        w->flip = 0;
        w->rec_pad[0] = 0;
        w->rec_pad[1] = 0;
        w->rec_pad[2] = 0;
        w->rec_pad[3] = 0;
        w->rec_pad[4] = 0;
        w->rec_pad[5] = 0;
        w->rec_pad[6] = 0;
    }
    return w;
}

/* 8C0B32AC: a spoke's place: its two orbits (polar_point of each radius and angle, under the identity matrix), added to
   where it was made (x and height), and its velocity the step from its last place */
void spoke_track(SpokePart *w)
{
    SpokeArm *e = w->extra;
    NJS_POINT3 b;

    njPushMatrixEx();
    njUnitMatrix(0);
    polar_point(e->rad_a, e->ang_a, &e->orb_a);
    polar_point(e->rad_b, e->ang_b, &b);
    njPopMatrixEx();
    w->p.vel.x = w->p.pos.x;
    w->p.vel.y = w->p.pos.y;
    w->p.pos.x = e->x0 + e->orb_a.x + b.x;
    w->p.pos.y = e->y + e->orb_a.y + b.y + e->lift;
    w->p.pos.z = e->z;
    w->p.vel.x = w->p.pos.x - w->p.vel.x;
    w->p.vel.y = w->p.pos.y - w->p.vel.y;
}

/* 8C0B336C: a spoke's step (family B). State 0: while it is under height 37.5 its ease turns (sin) and its z and lift
   follow; under 1.25 it is at rest and goes on. State 1: waits for its controller to end (then it lets go of it), its
   drift slows by 0.95 a frame. State 2: it grows (0.005 more a frame), and it ends (returns 1) when it is culled. Then the
   height goes up by the drift, both orbits turn, and it is placed. */
Sint32 spoke_step(SpokePart *w)
{
    SpokeArm *e = w->extra;

    if (w->state == 0) {
        if (e->y < 37.5f) {
            e->ease = e->ease + 0x80;
            if (e->ease < 0x4000) {
                Float s = njSin(e->ease);

                e->z = e->z0 * (1.0f - s);
                e->lift = (1.0f - s) * 10.0f;
            } else {
                e->z = 0.0f;
            }
        }
        if (e->y < 1.25f) {
            e->grow = 0.0f;
            w->state++;
        }
    } else if (w->state == 1) {
        if (((Task *)e->ctl - 1)->dying != 0) {
            e->ctl = 0;
            w->state++;
        }
        e->drift = e->drift * 0.95f;
    } else if (w->state == 2) {
        e->grow = e->grow + 0.005f;
        e->rad_a = e->rad_a + e->grow;
        e->z = e->z + e->grow;
        if (w->p.culled != 0) {
            return 1;
        }
    }
    e->y = e->y + e->drift;
    e->ang_a = e->ang_a + 0x80;
    e->ang_b = e->ang_b - e->spin;
    spoke_track(w);
    return 0;
}

/* 8C0B34B8: a spoke's dying (its part is gone): takes one off its controller's count, if it has one */
void spoke_part_dying(SpokePart *w)
{
    SpokeCtl *c = w->extra->ctl;

    if (c != 0) {
        c->left = c->left - 1;
    }
}

/* 8C0B34D0: makes the spokes from a spec (16 words): a controller with 24 parts, twelve rows of two. Row i's
   angles step 0x1555 a row; the two of a row are a half turn apart; the parts of an odd row are turned the other way.
   Each part's spec is the spec's words with its word 14 set to its side (row and column parity). */
void spoke_make(Sint32 *spec)
{
    Sint32 src[16];
    SpokeCtl *ctl;
    SpokePart *p;
    SpokeArm *e;
    Sint32 i, j, base, ang, a;
    Sint32 k;

    ctl = spoke_ctl_make(0x18, 0x4B0);
    for (k = 0; k < 16; k++) {
        src[k] = spec[k];
    }
    base = 0;
    for (i = 0; i < 12; i++) {
        a = (i & 1) == 0 ? 0xaaa : 0;
        ang = base + a + 0x4000;
        for (j = 0; j < 2; j++) {
            src[14] = (spec[14] & ~0xff) | ((j ^ i) & 1);
            p = (SpokePart *)part_b_make(src, 0x48);
            if (p != 0) {
                p->step = (Sint32 (*)(void *))spoke_step;
                p->dying = (void (*)(void *))spoke_part_dying;
                p->p.vel.z = 0.0f;
                p->p.rot_y = (i & 1) == 0 ? 0x8000 : 0;
                e = p->extra;
                e->ease = 0;
                e->unk_00 = 0;
                e->ang_a = base + a;
                e->ang_b = ang;
                e->rad_a = 17.5f;
                e->rad_b = 5.0f;
                e->x0 = p->p.pos.x;
                e->y = p->p.pos.y;
                e->z0 = p->p.pos.z;
                e->z = p->p.pos.z;
                e->drift = SPOKE_FRAME;
                e->spin = (i & 1) == 0 ? -0x200 : 0x100;
                e->lift = 10.0f;
                e->ctl = ctl;
                spoke_track((SpokePart *)p);
            }
            ang = ang + 0x8000;
        }
        base = base + 0x1555;
    }
}
