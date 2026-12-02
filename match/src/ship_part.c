/* ship_part.c: the parts that fly from a ship. ship_part_make (8C0A7FA4) makes a family C part at a ship, its step
   ship_part_step (8C0A7D50) holding it to the ship, turning it and flying it; part_b_spin_step (8C0A8064) is the
   step of a spinning family B part (part_b_spin_make, part_launch.c) */
#include "sdk.h"
#include "task.h"
#include "part.h"
#include "aim.h"
#include "player_update.h"
#include "polar_vel.h"
#include "shot.h"
#include "wisp.h"
#include "part_launch.h"
#include "game.h"
#include "ship_part.h"

/* 8C0A7FA4: makes the part (part_c_make, extra 0x24) from src (the caller's init struct, its byte +0x39 the
   frames), its step 8C0A7D50, and its extra room: speed 0.75, the ship for its place (aim_player_index), that
   ship's place, and its owner (the caller's work); then it is flung at speed 0.75 along the ship's heading */
PartC *ship_part_make(Uint8 *src, void *owner)
{
    PartC *p;
    ShipPartExtra *x;
    Player *ship;

    p = part_c_make((Sint32 *)src, 0x24);
    if (p != 0) {
        p->step = (Sint32 (*)(void *))ship_part_step;
        x = p->extra;
        x->released = 0;
        x->wobble = 0;
        x->speed = 0.75f;
        x->timer = 0;
        x->turn = 0;
        x->owner = owner;
        x->frames = src[0x39];
        x->ship = aim_player_index((Float *)&p->p.pos);
        ship = ships_q[x->ship];
        x->ship_pos[0] = ship->pos[0];
        x->ship_pos[1] = ship->pos[1];
        x->ship_pos[2] = ship->pos[2];
        part_vel_polar((Part *)p, x->speed);
    }
    return p;
}

/* 8C0A7D50: a ship part's step (its work a PartC, called each frame). Held to its ship (released 0): in state 0 its
   timer counts up, a wisp goes out at the ship's heading when it reaches 16, and past its frames it goes to state 1;
   state 1 turns the step up by 8 to 0x120, then state 2 runs it down by 16. Its owner's task ending, or 0x102 frames in
   state 2, lets it go. Each frame its place follows the ship's (lerped, 0.05 toward it), it turns toward the ship by
   aim_turn and flies at its wobbling speed. Let go, in state 2 and culled, it returns 1; otherwise 0 */
Sint32 ship_part_step(void *work)
{
    PartC *p = work;
    ShipPartExtra *x = p->extra;
    Sint32 kind;
    Sint32 angle;
    Sint32 old_rot_y;
    Sint32 d;

    if (x->released == 0) {
        if (x->owner != 0 && ((Task *)x->owner - 1)->dying != 0) {
            x->released = 1;
            x->owner = 0;
        }
        if (p->unk_68 == 2 && x->timer++ > 0x102) {
            x->released = 1;
            x->owner = 0;
        }
    }
    if (p->unk_68 == 0) {
        x->timer++;
        if (x->timer == 16) {
            kind = (p->p.hit.team & 1) != 0 ? 0x11 : 0x22;
            angle = aim_angle(2, (Float *)&p->p.pos);
            wisp_aim_a(0.5f, kind, (NJS_POINT3 *)&p->p.pos, angle);
        }
        if (x->timer > x->frames) {
            p->unk_68++;
            x->timer = 0;
            p->p.vel.x = 0.0f;
            p->p.vel.y = 0.0f;
        }
    } else if (p->unk_68 == 1) {
        if (x->turn < 0x120) {
            x->turn += 8;
        } else {
            x->timer = 0;
            p->unk_68++;
        }
    } else if (p->unk_68 == 2) {
        if (x->released != 0) {
            if (x->turn > 0) {
                x->turn -= 16;
            }
            if (p->p.culled != 0) {
                return 1;
            }
        }
    }

    old_rot_y = p->p.rot_y;
    x->ship_pos[0] = ships_q[x->ship]->pos[0] * 0.05f + x->ship_pos[0] * 0.95f;
    x->ship_pos[1] = ships_q[x->ship]->pos[1] * 0.05f + x->ship_pos[1] * 0.95f;
    angle = (Sint32)(atan2f(p->p.pos.x - x->ship_pos[0], x->ship_pos[1] - p->p.pos.y) * 10430.381f);
    p->p.rot_y = aim_turn((Sint32)&p->p.pos, p->p.rot_y, x->turn, angle);
    x->wobble += 0x100;
    x->speed = njCos((Sint16)x->wobble) * 0.125f + 0.625f;
    part_vel_polar(&p->p, x->speed);
    p->p.pos.x += p->p.vel.x;
    p->p.pos.y += p->p.vel.y;
    d = angle_diff(p->p.rot_y, old_rot_y);
    p->p.rot_z = (Sint32)((Float)(d << 5) * 0.05f + (Float)p->p.rot_z * 0.95f);
    return 0;
}

/* 8C0A8064: a spinning family B part's step (part_b_spin_make, part_launch.c; its extra SpinExtra). Once culled in a
   state past 0 it returns 1. State 0: its counter counts up, and past 16 a wisp goes out at the heading, then state 1.
   State 1 turns the step up by 8 to 0x120, then state 2 runs it down by 16 after 0xF0 frames. Each frame its heading
   turns toward the place's angle (aim_turn) and it flies at a speed wobbling with its cosine. Returns 0 */
Sint32 part_b_spin_step(void *work)
{
    PartB *p = work;
    SpinExtra *x = p->extra;
    Sint32 kind;
    Sint32 angle;

    if (U8(p->unk_68) != 0 && p->p.culled != 0) {
        return 1;
    }
    if (U8(p->unk_68) == 0) {
        if (x->counter++ > 16) {
            kind = (p->p.hit.team & 1) != 0 ? 0x11 : 0x22;
            angle = aim_angle(2, (Float *)&p->p.pos);
            wisp_aim_a(0.5f, kind, (NJS_POINT3 *)&p->p.pos, angle);
            p->unk_68++;
            x->counter = 0;
            p->p.vel.x = 0.0f;
            p->p.vel.y = 0.0f;
        }
    } else if (U8(p->unk_68) == 1) {
        if (x->power < 0x120) {
            x->power += 8;
        } else {
            x->counter = 0;
            p->unk_68++;
        }
    } else if (U8(p->unk_68) == 2) {
        if (x->counter++ > 0xF0) {
            if (x->power > 0) {
                x->power -= 16;
            }
        }
    }

    angle = (Sint32)(atan2f(p->p.pos.x, -p->p.pos.y) * 10430.381f);
    p->p.rot_y = aim_turn((Sint32)&p->p.pos, p->p.rot_y, x->power, angle);
    x->angle += 0x100;
    x->r = njCos((Sint16)x->angle) * 0.175f + 0.575f;
    part_vel_polar(&p->p, x->r);
    p->p.pos.x += p->p.vel.x;
    p->p.pos.y += p->p.vel.y;
    return 0;
}
