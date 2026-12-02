/* boss_move.c: the stage boss's moving parts. boss_path_point gives a place on a path of 167 units (a
   rectangle-like track: 43 along, 83.5 in, and back); boss_swing_rot and boss_swing_move turn and move the boss by a
   swing of its phase (a cosine, from 0 to 1 and back); boss_pose_init sets its angles from the stage's values;
   boss_pose_timer_make and boss_pose_timer_update send the boss on to its next part when its height is above the timer's time. */
#include "sdk.h"
#include "task.h"
#include "boss_move.h"

extern Uint8 stage_state_q[];                            /* 8C1E7D24: the stage script's state (script.h) */
extern void FUN_8c098b48(BossMove *boss, Sint8 kind, Sint8 n);   /* 8C098B48: the boss's next part (not named) */

/* 8C09819C: the place on the path for t (0 to 1, in fr4): x, y and z = -5 */
void boss_path_point(Float t, Float *out)
{
    Float v;

    v = t * 167.0f;
    if (43.0f <= v) {
        if (83.5f <= v) {
            v = v - 83.5f;
            if (43.0f <= v) {
                out[0] = 21.5f;
                out[1] = (v - 43.0f) + -14.0f;
            } else {
                out[0] = v + -21.5f;
                out[1] = -14.0f;
            }
        } else {
            out[0] = -21.5f;
            out[1] = 26.5f - (v - 43.0f);
        }
    } else {
        out[0] = 21.5f - v;
        out[1] = 26.5f;
    }
    out[2] = -5.0f;
}

/* 8C098234: the boss turns about x by its phase: from 0 at the start of the swing to 6144 (a sixth of a turn) at its
   middle and back (cosine of twice the phase up to 0x4000; past it, 6144) */
void boss_swing_rot(BossMove *b)
{
    Float f;

    if (b->phase < 0x4000) {
        f = njCos(b->phase << 1);
        f = 1.0f - (f + 1.0f) * 0.5f;
    } else {
        f = 1.0f;
    }
    njRotateX(0, (Sint32)(f * 6144.0f));
}

/* 8C098280: the boss moves: its place by its phase (y by 0.4 f, z by -6.2 f, f from the cosine of the phase) and
   turns about x by -4096 f (f from the cosine of the phase itself, up to 0x8000) */
void boss_swing_move(BossMove *b)
{
    Float f;

    if (b->phase < 0x4000) {
        f = njCos(b->phase << 1);
        f = 1.0f - (f + 1.0f) * 0.5f;
    } else {
        f = 1.0f;
    }
    njTranslate(0, 0.0f, f * 0.4f, f * -6.2f);
    if (b->phase < 0x8000) {
        f = njCos(b->phase);
        f = 1.0f - (f + 1.0f) * 0.5f;
    } else {
        f = 1.0f;
    }
    njRotateX(0, (Sint32)(f * -4096.0f));
}

/* 8C098450: the boss's angles from the stage's values (negated x; y and z as they are), and its height (20 - a
   value - 5) */
void boss_pose_init(BossMove *b)
{
    b->ang_x = -*(Sint32 *)(stage_state_q + 0x144);
    b->ang_y = *(Sint32 *)(stage_state_q + 0x14C);
    b->ang_z = *(Sint32 *)(stage_state_q + 0x150);
    b->height = (20.0f - *(Float *)(stage_state_q + 0x158)) - 5.0f;
}

/* 8C09849C: a timer's update: when the boss's height is above the timer's time, the boss goes to its next part
   (8C098B48: the timer's kind, 1), and the timer ends */
void boss_pose_timer_update(void *work)
{
    BossTimer *t = work;

    if (t->time < t->boss->height) {
        FUN_8c098b48(t->boss, (Sint8)t->kind, 1);
        task_end(t);
    }
}

/* 8C0984D4: makes a boss timer (task boss_pose_timer_update, list 4, work 0xC) for a boss, a kind and a time */
void boss_pose_timer_make(BossMove *boss, Sint32 kind, Float time)
{
    BossTimer *t;

    t = task_create(boss_pose_timer_update, 0, 0xC, 4);
    if (t != 0) {
        t->boss = boss;
        t->kind = kind;
        t->time = time;
    }
}
