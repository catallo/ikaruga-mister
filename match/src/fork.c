/* fork.c: the forks (fork.h). A fork is a family B part whose dying routine, fork_split, makes two forks at its place
   (5 either side of it along x, each moving outward) while its generation is under 2. The control task fork_ctl_update
   sends a fork out of its left or right arm each cycle and moves that arm along x; its count is the live forks. */
#include "sdk.h"
#include "task.h"
#include "part.h"
#include "script.h"
#include "fork.h"

extern Sint32 fork_step(void *work);             /* 8C0B36C4: a fork's step (not named yet) */

/* 8C0B37FC: a fork's dying routine (hit points gone). Its parent's count goes down. Then, while its generation is
   under 2, two forks are made from its place (fork_make): one at x - 5, one at x + 5, both with its y, z and angles,
   velocity 0.15 up, their x velocity 1.125 times its own, the first one outward (down) and the second the other way. */
void fork_split(void *work)
{
    PartB *w = work;
    ForkLink *o = w->extra;
    ForkSpec s;
    Float v;

    if (o->parent != 0) {
        o->parent->count = o->parent->count - 1;
    }
    if (o->gen < 2) {
        s.gen = o->gen + 1;
        s.pos[1] = w->p.pos.y;
        s.pos[2] = w->p.pos.z;
        s.rot[0] = w->p.rot_x;
        s.rot[1] = w->p.rot_y;
        s.rot[2] = w->p.rot_z;
        v = w->p.vel.x;
        if (0.0f < v) {
            v = -v;
        }
        s.vel_x = v * 1.125f;
        s.vel_y = 0.15f;
        s.team = (w->p.hit.team & 1) == 0;
        s.pos[0] = w->p.pos.x - 5.0f;
        fork_make(&s, o->parent);
        s.pos[0] = w->p.pos.x + 5.0f;
        v = w->p.vel.x;
        if (v <= 0.0f) {
            v = -v;
        }
        s.vel_x = v * 1.125f;
        fork_make(&s, o->parent);
    }
}

/* 8C0B3904: makes a fork (part_b_make, extra 0xC) from the spec: its step fork_step and its dying fork_split; flags
   0x06 (out of the hit list, its kill 0x42); its velocity the spec's x and y (z 0); its link: the spec's generation and
   the parent, whose count goes up by one */
void fork_make(ForkSpec *src, ForkCtl *parent)
{
    PartB *b = part_b_make((Sint32 *)src, 12);
    ForkLink *o;

    if (b != 0) {
        b->step = fork_step;
        b->dying = fork_split;
        b->flags = b->flags | 6;
        b->p.vel.x = src->vel_x;
        b->p.vel.y = src->vel_y;
        b->p.vel.z = 0.0f;
        o = b->extra;
        o->unk_00 = 0;
        o->unk_02 = 0;
        o->unk_03 = 0;
        o->parent = parent;
        o->gen = src->gen;
        if (parent != 0) {
            parent->count = parent->count + 1;
        }
    }
}

/* 8C0B398C: the fork control's update. It ends when the stage's section is 2. Its timer runs 24 frames; each time it
   runs out the cycle goes up by one. Cycles 1 to 12: an odd one sends a fork from the right arm (then the arm's x goes
   down by 7.5, wrapping at -18.75 to 18.75) and an even one from the left arm (x up by 7.5, wrapping past 18.75 to
   -18.75). From cycle 13 it waits until fewer than 8 forks are live, or the cycle is 24, then swaps the arms' team
   bytes and starts the cycle again from 0. */
void fork_ctl_update(void *work)
{
    ForkCtl *c = work;

    if (stage_state_q.section == 2) {
        task_end(work);
        return;
    }
    if (c->timer == 0) {
        c->cycle = c->cycle + 1;
        if (c->cycle < 13) {
            if ((c->cycle & 1) == 0) {
                fork_make(&c->left, c);
                c->left.pos[0] = c->left.pos[0] + 7.5f;
                if (18.75f < c->left.pos[0]) {
                    c->left.pos[0] = -18.75f;
                }
            } else {
                fork_make(&c->right, c);
                c->right.pos[0] = c->right.pos[0] - 7.5f;
                if (c->right.pos[0] < -18.75f) {
                    c->right.pos[0] = 18.75f;
                }
            }
        } else if (c->count < 8 || c->cycle == 24) {
            c->left.team = c->left.team ^ 1;
            c->right.team = c->right.team ^ 1;
            c->cycle = 0;
        }
        c->timer = 24;
    } else {
        c->timer = c->timer - 1;
    }
}

/* 8C0B3A78: makes the fork control (fork_ctl_update, list 3, work 0x88): no forks, timer 0; the left arm at x -18.75,
   y 42.5, velocity -0.275 (team 0, generation 0); the right arm at x 18.75, y 42.5, velocity 0.275 (team 1) */
void fork_ctl_make(void)
{
    ForkCtl *c = task_create(fork_ctl_update, 0, 0x88, 3);

    if (c != 0) {
        c->timer = 0;
        c->count = 0;
        c->unk_04 = 0;
        c->on = 1;
        c->cycle = 0;
        c->left.pos[0] = -18.75f;
        c->left.pos[1] = 42.5f;
        c->left.pos[2] = 0.0f;
        c->left.rot[0] = 0;
        c->left.rot[1] = 0;
        c->left.rot[2] = 0;
        c->left.vel_x = -0.275f;
        c->left.vel_y = 0.0f;
        c->left.team = 0;
        c->left.gen = 0;
        c->right.pos[0] = 18.75f;
        c->right.pos[1] = 42.5f;
        c->right.pos[2] = 0.0f;
        c->right.rot[0] = 0;
        c->right.rot[1] = 0;
        c->right.rot[2] = 0;
        c->right.vel_x = 0.275f;
        c->right.vel_y = 0.0f;
        c->right.team = 1;
        c->right.gen = 0;
    }
}
