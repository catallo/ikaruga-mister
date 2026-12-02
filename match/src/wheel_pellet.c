/* wheel_pellet.c: the pellets flung from the boss wheel's arms (wheel_pellet.h). An pellet is made at a place with a speed given by
   its angle and length (wheel_pellet_make); it is drawn where it is if it is in view, and when a ship is near it is put
   in the hit list; it moves on each frame, its sprite turns every other count, and it ends at the edge of the view,
   or when it is absorbed or hits something (its hp at 0: a puff). */
#include "sdk.h"
#include "task.h"
#include "ikmath.h"
#include "player_update.h"
#include "ship_pair_rise.h"
#include "sprite.h"
#include "collide.h"
#include "object.h"
#include "absorb.h"
#include "area.h"
#include "debris.h"
#include "wheel_pellet.h"

extern Uint32 g_frame;                          /* 8C174E00: frames since the start */
extern Sint32 g_frame_run;                      /* 8C174E04: frames of tasks run by game_frame */
extern NJS_POINT2 DAT_8c0f6c04;                 /* 8C0F6C04: the pellet's scale */
extern HitPart DAT_8c0f6bfc[];                  /* 8C0F6BFC: the pellet's bounds of parts */

/* 8C0BEC48: whether the point is within 7.5 of a ship in play: ship 0 if play_mode has bit 0, ship 1 if bit 1 (the
   distance squared is under 56.25) */
Sint32 wheel_pellet_near_ship(Float *pos)
{
    Float dx, dy;

    if ((play_mode & 1) != 0) {
        Player *s = ships_q[0];
        dx = pos[0] - s->pos[0];
        dy = pos[1] - s->pos[1];
        if (dy * dy + dx * dx < 56.25f) {
            return 1;
        }
    }
    if ((play_mode & 2) != 0) {
        Player *s = ships_q[1];
        dx = pos[0] - s->pos[0];
        dy = pos[1] - s->pos[1];
        if (dy * dy + dx * dx < 56.25f) {
            return 1;
        }
    }
    return 0;
}

/* 8C0BECC0: an pellet's draw: in view (|x| <= 30, |y| <= 40) it is drawn at its place, its depth with the flicker, its
   sprite (the set plus the frame) at its angle; if it is not the frame's flicker side and a ship is near it, it goes in
   the hit list as side 4 */
void wheel_pellet_draw(void *work)
{
    WheelPellet *o = work;
    Float z;
    Uint32 odd;

    if (-30.0f <= o->pos.x && o->pos.x <= 30.0f && -40.0f <= o->pos.y && o->pos.y <= 40.0f) {
        njPushMatrixEx();
        njTranslate(0, o->pos.x, o->pos.y, o->pos.z - (Float)*(Sint32 *)((Uint8 *)DAT_8c1e7e90 + 8));
        if ((o->hit.team & 1) != 0) {
            if ((g_frame & 1) != 0) {
                z = o->depth - 5e-05f;
            } else {
                z = o->depth + 5e-05f;
            }
        } else {
            if ((g_frame & 1) != 0) {
                z = o->depth + 5e-05f;
            } else {
                z = o->depth - 5e-05f;
            }
        }
        sprite_draw_here_z(z, o->flags, o->sprite + o->frame, o->scale, o->angle);
        odd = (g_frame_run & 1) ^ (o->hit.team & 1);
        if (odd == 0 && wheel_pellet_near_ship(&o->pos.x)) {
            hit_list_add(4, &o->hit);
        }
        njPopMatrixEx();
    }
}

/* 8C0BEE04: an pellet's update: it ends when it is past the view's edge (its margin beyond |x| 30 or |y| 40), and when its
   hp is 0 (absorbed: a puff of it) or it is in an area, or has a side bit (23), or the stage's flag 2 is clear its
   debris burst comes (ends too); otherwise it moves by its speed, and every other count its frame goes on (0 to 3) */
void wheel_pellet_update(void *work)
{
    WheelPellet *o = work;
    Float m = o->margin;
    Uint8 count;

    if (o->pos.x < -30.0f - m || 30.0f + m < o->pos.x || o->pos.y < -40.0f - m || 40.0f + m < o->pos.y) {
        task_end(o);
        return;
    }
    if (o->hit.hp == 0) {
        absorb_puff_one((AbsorbSrc *)o);
        task_end(o);
        return;
    }
    if (area_probe((Float *)o) == 0 && o->hit.flag == 0 && (((Uint8 *)&stage_state_q)[0x2C] & 2) == 0) {
        o->pos.x = o->pos.x + o->vel.x;
        o->pos.y = o->pos.y + o->vel.y;
        count = o->count;
        o->count = count + 1;
        if ((count & 1) != 0) {
            o->frame = o->frame + 1;
            o->frame = o->frame & 3;
        }
    } else {
        debris_burst((Debris *)o);
        task_end(o);
    }
}

/* 8C0BEF14: makes an pellet for a parent object: its place (pos: x, y, and the depth z, or 1.0005 if it is 0), its speed
   (the length in fr4 at the angle), its hit object (obj_init with team, hp 1, power 1) and its sprite (0x10404) and
   scale; returns the pellet, or 0 when no task was made */
void *wheel_pellet_make(void *parent, Sint32 team, Float *pos, Angle ang, Float len)
{
    WheelPellet *o;
    Float vel[3];

    njPushMatrixEx();
    njUnitMatrix(0);
    polar_point(len, ang, (NJS_POINT3 *)vel);
    njPopMatrixEx();
    o = task_create(wheel_pellet_update, wheel_pellet_draw, 0x78, 4);
    if (o == 0) {
        return 0;
    }
    o->pos.x = pos[0];
    o->pos.y = pos[1];
    if (pos[2] == 0.0f) {
        o->depth = 1.000499963760376f;
    } else {
        o->depth = pos[2];
    }
    o->pos.z = 0.0f;
    o->vel.x = vel[0];
    o->vel.y = vel[1];
    o->vel.z = vel[2];
    o->margin = 0.0f;
    o->parent = parent;
    o->angle = ang;
    o->frame = 0;
    o->count = 0;
    o->sprite = 0x10404;
    o->scale = &DAT_8c0f6c04;
    obj_init(&o->hit, team, 1, 1, DAT_8c0f6bfc, DAT_8c0f6bfc);
    if (o->scale == 0) {
        o->flags = 0;
    } else {
        o->flags = 2;
    }
    o->flags = o->flags | (((o->hit.team & 1) == 0) << 16) | 0x800000;
    return o;
}
