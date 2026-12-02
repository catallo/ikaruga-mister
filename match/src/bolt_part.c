/* bolt_part.c: the bolt parts, made by FUN_8c0d4908 (BoltPart, bolt_part.h). Three kinds: shot (waits 60 frames, then
   shoots a bolt at the ship every 4 frames for 40 frames, and rises), sway (its speed sways sideways toward its side,
   then it shoots every 4 frames for 60 frames while it turns back to rest), and rise (its fall slows by 0.04 a frame
   until it stops falling). Each moves on by its velocity. The shots are bolt_aim_b's (speed 0.75) from its bolt place
   at the aim angle (kind 0x11 for team bit 0, else 0x22). */
#include "sdk.h"
#include "part.h"
#include "aim.h"
#include "bolt.h"
#include "bolt_part.h"

/* 8C0D4D9C: a shot part's step: 60 frames waiting; then a bolt every 4 frames (fired set, its flag and unk_6c clear)
   for 40 frames; then the phase goes up. It moves on by its vy. Returns 0 */
Sint32 bolt_shot_step(void *work)
{
    BoltPart *b = work;
    Uint16 n;

    if (b->phase == 0) {
        n = *b->count + 1;
        *b->count = n;
        if (n == 60) {
            b->phase = b->phase + 1;
            *b->count = 0;
        }
    } else if (b->phase == 1) {
        n = *b->count + 1;
        *b->count = n;
        if ((n & 3) == 0) {
            bolt_aim_b(0.75f, (b->p.hit.team & 1) ? 0x11 : 0x22, &b->bolt_pos, b->p.rot_y);
            b->fired = 1;
            b->flag = 0;
            b->unk_6c = 0.0f;
        }
        if (*b->count > 40) {
            b->phase = b->phase + 1;
            *b->count = 0;
        }
    }
    b->p.pos.y = b->p.pos.y + b->p.vel.y;
    return 0;
}

/* 8C0D4E5C: makes a shot part from src (FUN_8c0d4908): its step bolt_shot_step, its velocity (0, -0.25, 0), its count 0 */
void bolt_shot_make(Sint32 *src)
{
    BoltPart *b;

    b = FUN_8c0d4908(src, 2);
    if (b != 0) {
        b->step = bolt_shot_step;
        b->p.vel.y = -0.25f;
        b->p.vel.z = 0.0f;
        b->p.vel.x = 0.0f;
        *b->count = 0;
    }
}

/* 8C0D4EA8: a sway part's step. Phase 0: its vy goes up 0.01 a frame and, while it is above 0, its vx goes toward
   its side by 0.01 (x below 0 is the left side); then its count past 100 goes to phase 1. Phase 1: vx goes back by
   0.01 toward its side and vy down by 0.01, until vy is below 0, then phase 2 and both speeds 0. Phase 2: a bolt every
   4 frames (fired set, flag 1) for 60 frames, then phase 3 with flag 0. Its aim angle is set each frame and it moves on */
Sint32 bolt_sway_step(void *work)
{
    BoltPart *b = work;
    Float side;
    Uint16 n;

    if (b->phase == 0) {
        b->p.vel.y = b->p.vel.y + 0.01f;
        if (b->p.vel.y > 0.0f) {
            side = (b->p.pos.x < 0.0f) ? -1.0f : 1.0f;
            b->p.vel.x = b->p.vel.x + side * 0.01f;
        }
        n = *b->count + 1;
        *b->count = n;
        if (n > 100) {
            b->phase = b->phase + 1;
            *b->count = 0;
        }
    } else if (b->phase == 1) {
        side = (b->p.pos.x < 0.0f) ? -1.0f : 1.0f;
        b->p.vel.x = b->p.vel.x - side * 0.01f;
        b->p.vel.y = b->p.vel.y - 0.01f;
        if (b->p.vel.y < 0.0f) {
            b->phase = b->phase + 1;
            b->p.vel.y = 0.0f;
            b->p.vel.x = 0.0f;
        }
    } else if (b->phase == 2) {
        n = *b->count + 1;
        *b->count = n;
        if ((n & 3) == 0) {
            bolt_aim_b(0.75f, (b->p.hit.team & 1) ? 0x11 : 0x22, &b->bolt_pos, b->p.rot_y);
            b->fired = 1;
            b->flag = 1;
            b->unk_6c = 0.0f;
        }
        if (*b->count > 60) {
            b->phase = b->phase + 1;
            *b->count = 0;
            b->flag = 0;
            b->unk_6c = 0.0f;
        }
    }
    b->p.rot_y = aim_angle(2, (Float *)&b->p.pos);
    b->p.pos.x = b->p.pos.x + b->p.vel.x;
    b->p.pos.y = b->p.pos.y + b->p.vel.y;
    return 0;
}

/* 8C0D5024: makes a sway part from src (FUN_8c0d4908): its step bolt_sway_step, its velocity (0, -0.95, 0), its count 0 */
void bolt_sway_make(Sint32 *src)
{
    BoltPart *b;

    b = FUN_8c0d4908(src, 2);
    if (b != 0) {
        b->step = bolt_sway_step;
        b->p.vel.x = 0.0f;
        b->p.vel.y = -0.95f;
        b->p.vel.z = 0.0f;
        *b->count = 0;
    }
}

/* 8C0D5070: a rising part's step: in phase 0 its vy goes up by 0.04 a frame until it is 0 or more (then phase 1 and
   vy 0); it moves on by its velocity. Returns 0 */
Sint32 bolt_rise_step(void *work)
{
    BoltPart *b = work;

    if (b->phase == 0) {
        b->p.vel.y = b->p.vel.y + 0.04f;
        if (!(b->p.vel.y < 0.0f)) {
            b->phase = b->phase + 1;
            b->p.vel.y = 0.0f;
        }
    }
    b->p.pos.x = b->p.pos.x + b->p.vel.x;
    b->p.pos.y = b->p.pos.y + b->p.vel.y;
    return 0;
}

/* 8C0D50C8: makes a rising part from src (FUN_8c0d4908): its step bolt_rise_step, its velocity (0, -1.75, 0), its count 0 */
void bolt_rise_make(Sint32 *src)
{
    BoltPart *b;

    b = FUN_8c0d4908(src, 2);
    if (b != 0) {
        b->step = bolt_rise_step;
        b->p.vel.x = 0.0f;
        b->p.vel.y = -1.75f;
        b->p.vel.z = 0.0f;
        *b->count = 0;
    }
}
