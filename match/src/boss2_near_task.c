/* boss2_near_task.c: the second boss's near pieces that fall: the task side of boss2_near_draw (boss2_near.c). The
   piece is made by boss2_near_make (task boss2_near_update, draw boss2_near_draw, work 0xd4 + extra, list 1) from its
   spec, with its common part, its hit marker and its area; boss2_near_spawn makes one with no extra room and sets its
   fall (boss2_near_init). Each frame the update either ends the piece when its hit points have run out (kill_fx and a
   sound) or runs its fall (boss2_near_fall) and, while it is in view, steps its motion and probes its area. */
#include "sdk.h"
#include "task.h"
#include "camera.h"
#include "sound.h"
#include "spray.h"
#include "motion.h"
#include "area.h"
#include "collide.h"
#include "stage_bar.h"
#include "body.h"
#include "boss2_near.h"
#include "boss2_near_task.h"

void hit_marker_make(void *owner, void *a, void *b, void *c, Float f);   /* 8C0A68F0 (shot_fx.c) */

/* 8C0AB1A8: the piece's fall: it ends once it is below 0 and its draw was culled; else its height goes down by its
   speed (the fall's speed, +0x14) */
Sint32 boss2_near_fall(void *work)
{
    Boss2Near *w = work;

    if (w->p.pos.y < 0.0f && w->p.culled != 0) {
        return 1;
    }
    w->p.pos.y = w->p.pos.y + w->p.vel.y;
    return 0;
}

/* 8C0AB1D4: sets a made piece's fall: no sideways speed, its speed down 0.1 a frame, and its step (boss2_near_fall) */
void boss2_near_init(Boss2Near *w, Sint32 *spec)
{
    w->p.vel.x = 0.0f;
    w->p.vel.y = -0.1f;
    w->p.vel.z = 0.0f;
    w->step = boss2_near_fall;
}

/* 8C0AB034: the piece's update: its stage event (stage_bar_set); with its hit points run out, it bursts (kill_fx,
   a sound) and ends; else its step runs (ends the piece when it says so), its motion steps (motion 0x30002 at its
   frame, at the speed kept at +0x70) and it probes its area while it is above 37.5 */
void boss2_near_update(void *work)
{
    Boss2Near *w = work;

    stage_bar_set(&w->p.hit);
    if (*(Uint16 *)((Uint8 *)w + 0x30) == 0) {
        w->p.pos.z += 2.5f;
        kill_fx(0xC2, (Uint8 *)&w->p.hit, &w->p.pos, (Uint32)&w->p.vel, 2.5f, 5);
        snd_shot_play(&w->p.pos, 6);
        task_end(w);
        return;
    }
    if (w->step(w) != 0) {
        task_end(w);
        return;
    }
    motion_step(1, 0x30002, 0, &w->frame, *(Float *)((Uint8 *)w + 0x70));
    if (w->p.pos.y < 37.5f) {
        area_add(&w->p.pos.x, (Area *)((Uint8 *)w + 0x74));
    }
}

/* 8C0AB0FC: makes a near piece (task boss2_near_update, draw boss2_near_draw, work 0xd4 + extra, list 1) from its
   spec: its frame and motion speed (1), its common part (part_make, 8), its hit marker (at 37.5), its area (box_init
   with four points) and the pointer to its extra room. Returns it (0 when there is no room) */
Boss2Near *boss2_near_make(Sint32 *spec, Uint32 extra)
{
    Boss2Near *w = task_create(boss2_near_update, boss2_near_draw, 0xD4 + extra, 1);

    if (w == 0) {
        return 0;
    }
    *(Uint8 *)((Uint8 *)w + 0x68) = 0;
    *(Float *)((Uint8 *)w + 0x6C) = 0.0f;
    *(Float *)((Uint8 *)w + 0x70) = 1.0f;
    part_make((Uint8 *)w, spec, 8, 0, 0x8C0E8A30);
    hit_marker_make(w, (Uint8 *)w + 0x8C, (Uint8 *)w + 0x28, (Uint8 *)w + 8, 37.5f);
    box_init((HitBox *)((Uint8 *)w + 0x74), (Float *)0x8C0E8A48, 4);
    *(void **)((Uint8 *)w + 0xD0) = (Uint8 *)w + 0xD4;
    return w;
}

/* 8C0AB200: makes a near piece from the spec with no extra room, and sets its fall (boss2_near_init). Returns it */
Boss2Near *boss2_near_spawn(Sint32 *spec)
{
    Boss2Near *w = boss2_near_make(spec, 0);

    if (w != 0) {
        boss2_near_init(w, spec);
    }
    return w;
}
