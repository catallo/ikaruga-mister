/* arm_shot.c: the boss's arm shot (match/include/arm_shot.h): it sweeps out on an arc from its boss, then falls and
   turns toward the ship, throwing wisps while its owner's flag asks; it blows up when its hit points are gone or its
   owner's flag says so (a kill burst and a sound). */
#include "sdk.h"
#include "task.h"
#include "collide.h"
#include "object.h"
#include "kill_burst.h"
#include "sound.h"
#include "aim.h"
#include "wisp.h"
#include "ikmath.h"
#include "arm_shot.h"

extern void FUN_8c09c1d4(void *work);                 /* 8C09C1D4: the arm shot's draw (boss1's: boss1_arm_draw) */
extern void stage_bar_set(void *ev);                  /* 8C08FF98 */
extern Float rand_f(void);                            /* 8C07954C: -1 to 1 */
extern NJS_POINT3 DAT_8c0e70bc;                       /* 8C0E70BC: the burst's velocity (copied to the stack) */
extern HitPart DAT_8c0e70c8;                          /* 8C0E70C8: the hit object's first bounds of parts */
extern HitPart DAT_8c0e70d0;                          /* 8C0E70D0: its second bounds of parts */

/* 8C09C2A4: an arm shot's update. Its hit object is set in the stage bar; it blows up when its hit points are gone
   or its owner's flag 0x80 is set (a kill burst at its place, a sound, the end). Else: on the arc (state 0) its angle
   goes up by 0x100 a frame to 0x4000 and it sweeps from start to end, its speed on the arc; at the arc's end its
   hit object stops being hittable and it goes to state 1, which turns its aim toward the ship while its owner's flag
   0x40 is not set; that flag makes it fall (state 2), drifting sideways until its done byte ends it. The arm flies
   on: its spin, and its owner's flag bit 0 makes a wisp (cleared then) from its place at its aim. */
void arm_shot_update(void *work)
{
    ArmShot *a = work;
    Float s, c;
    Uint8 flags;
    Uint32 team;
    Sint32 ang;
    NJS_POINT3 vel;

    stage_bar_set(&a->hit);
    flags = *a->owner;
    if (a->hit.hp == 0 || (flags & 0x80) != 0) {
        vel = DAT_8c0e70bc;
        kill_burst(2.0f, 0xC2, &a->pos, &vel, 0xFFFF);
        snd_shot_play(&a->pos, 6);
        task_end(a);
        return;
    }
    if (a->state == 0) {
        if (a->t < 0x4000) {
            a->t = a->t + 0x100;
            s = njSin(a->t);
            a->pos.x = s * a->end.x + a->start.x * (1.0f - s);
            a->pos.y = s * a->end.y + a->start.y * (1.0f - s);
            a->pos.z = s * a->end.z + a->start.z * (1.0f - s);
            a->vel.x = a->start.x * (1.0f - s) + a->end.x * s * 0.85f;
            a->vel.y = a->start.y * (1.0f - s) + a->end.y * s * 0.85f;
            a->vel.z = s * 10.0f + a->start.z * (1.0f - s);
        } else {
            a->hit.kind = a->hit.kind & 0xFF7D;
            a->state = a->state + 1;
        }
    } else if (a->state == 1) {
        if ((flags & 0x40) != 0) {
            a->fall = 0.0f;
            a->state = a->state + 1;
        }
        if (a->step < 0x40) {
            a->step = a->step + 8;
        }
        a->heading = aim_turn_to(2, (Float *)&a->pos, a->heading, a->step);
    } else if (a->state == 2) {
        if (a->done != 0) {
            task_end(a);
            return;
        }
        if (a->fall < 0.5f) {
            a->fall = a->fall + 0.025f;
        }
        if (a->pos.x <= 0.0f) {
            s = -a->fall;
        } else {
            s = a->fall;
        }
        a->pos.x = a->pos.x + s;
        a->vel.x = a->pos.x * 0.85f;
    }
    if ((flags & 1) != 0) {
        if ((a->hit.team & 1) == 0) {
            team = 0x22;
        } else {
            team = 0x11;
        }
        ang = a->heading;
        if ((a->side & 1) != 0) {
            c = rand_f();
            ang = ang + (Sint32)(c * 6144.0f);
        }
        wisp_aim_a(0.5f, team, &a->pos, ang);
        *a->owner = *a->owner & 0xFE;
        a->side = a->side + 1;
    }
    if (a->spin > 0x200) {
        a->spin = a->spin - 0x20;
    }
    if (a->end.x <= 0.0f) {
        ang = -a->spin;
    } else {
        ang = a->spin;
    }
    a->rot_b = a->rot_b + ang;
}

/* 8C09C55C: makes an arm shot (task arm_shot_update, draw 8C09C1D4, work 0x94, list 3) at place pos, flying along
   dir (its arc's end, the place it sweeps to), owned by the boss's flag byte flag; side 0 is team 0x35, else 0x36 */
void arm_shot_create(Uint8 *flag, NJS_POINT3 *pos, NJS_POINT3 *dir, Uint8 side)
{
    ArmShot *a;
    Uint32 team;

    a = task_create(arm_shot_update, FUN_8c09c1d4, 0x94, 3);
    if (a != 0) {
        a->owner = flag;
        a->state = 0;
        a->done = 0;
        a->t = 0;
        a->start = *pos;
        a->end = *dir;
        a->rot_a = 0x4000;
        a->heading = 0x8000;
        a->rot_b = 0;
        a->side = side;
        a->spin = 0x1000;
        if (side == 0) {
            team = 0x35;
        } else {
            team = 0x36;
        }
        a->step = 0;
        obj_make(a, &a->hit, team, 0xF0, 1, &DAT_8c0e70c8, &DAT_8c0e70d0);
        a->hit.kind = a->hit.kind | 0x82;
    }
}
