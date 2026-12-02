/* wisp_part.c: the wisp parts: family B parts (part_b_make) that shoot wisps at the ship (wisp_aim_a, from the aim
   angle of aim_angle) and move on by their velocity. Four kinds: fire (waits 120 frames, then shoots for 60, one
   every 16 frames, and falls), x (slides sideways, for ever), rise (rises, then shoots like fire), and arc (waits
   60 frames, shoots for 90 (one every 32), and drifts, its sideways speed turning by the extra room's float). The
   count of each is the short at +4 of its extra room. */
#include "sdk.h"
#include "part.h"
#include "aim.h"
#include "wisp.h"
#include "wisp_part.h"

/* 8C0D4994: a fire wisp's step: 120 frames waiting; then 60 frames of shots, one every 16 frames at the ship's angle
   (kind 0x11 for team bit 0, else 0x22); then it only moves on by its velocity. Returns 0 (it ends by its caller) */
Sint32 wisp_fire_step(void *work)
{
    PartB *b = work;
    Uint16 *count = (Uint16 *)((Uint8 *)b->extra + 4);
    Sint32 angle;

    if (b->unk_68 == 0) {
        *count = *count + 1;
        if (*count == 120) {
            b->unk_68 = b->unk_68 + 1;
            *count = 0;
        }
    } else if (b->unk_68 == 1) {
        *count = *count + 1;
        if ((*count & 15) == 0) {
            angle = aim_angle(2, (Float *)&b->p.pos);
            wisp_aim_a(0.4f, (b->p.hit.team & 1) ? 0x11 : 0x22, &b->p.pos, angle);
        }
        if (*count > 60) {
            b->unk_68 = b->unk_68 + 1;
            *count = 0;
        }
    }
    b->p.pos.y = b->p.pos.y + b->p.vel.y;
    return 0;
}

/* 8C0D4A54: makes a fire wisp from src (part_b_make, room 8): its step wisp_fire_step, its velocity (0, -0.25, 0),
   its count 0 */
void wisp_fire_make(Sint32 *src)
{
    PartB *b;

    b = part_b_make(src, 8);
    if (b != 0) {
        b->step = wisp_fire_step;
        b->p.vel.x = 0.0f;
        b->p.vel.y = -0.25f;
        b->p.vel.z = 0.0f;
        *(Uint16 *)((Uint8 *)b->extra + 4) = 0;
    }
}

/* 8C0D4A9C: an x wisp's step: it moves on by its sideways speed; returns 0 */
Sint32 wisp_x_step(void *work)
{
    PartB *b = work;

    b->p.pos.x = b->p.pos.x + b->p.vel.x;
    return 0;
}

/* 8C0D4AB0: makes an x wisp from src (part_b_make, room 8): its step wisp_x_step, its velocity (-0.25, 0, 0), its
   count 0 */
void wisp_x_make(Sint32 *src)
{
    PartB *b;

    b = part_b_make(src, 8);
    if (b != 0) {
        b->step = wisp_x_step;
        b->p.vel.x = -0.25f;
        b->p.vel.y = 0.0f;
        b->p.vel.z = 0.0f;
        *(Uint16 *)((Uint8 *)b->extra + 4) = 0;
    }
}

/* 8C0D4AF8: a rising wisp's step: 80 frames waiting; then its rise speed goes up 0.01 a frame until it is above 0
   (then 0); then 60 frames of shots (as fire wisps, one every 16 frames); then only it moves on */
Sint32 wisp_rise_step(void *work)
{
    PartB *b = work;
    Uint16 *count = (Uint16 *)((Uint8 *)b->extra + 4);
    Uint16 n;
    Sint32 angle;

    if (b->unk_68 == 0) {
        *count = *count + 1;
        if (*count == 80) {
            b->unk_68 = b->unk_68 + 1;
            *count = 0;
        }
    } else if (b->unk_68 == 1) {
        b->p.vel.y = b->p.vel.y + 0.01f;
        if (b->p.vel.y > 0.0f) {
            b->unk_68 = b->unk_68 + 1;
            b->p.vel.y = 0.0f;
        }
    } else if (b->unk_68 == 2) {
        n = *count + 1;
        *count = n;
        if ((n & 15) == 0) {
            angle = aim_angle(2, (Float *)&b->p.pos);
            wisp_aim_a(0.4f, (b->p.hit.team & 1) ? 0x11 : 0x22, &b->p.pos, angle);
        }
        if (*count > 60) {
            b->unk_68 = b->unk_68 + 1;
            *count = 0;
        }
    }
    b->p.pos.x = b->p.pos.x + b->p.vel.x;
    b->p.pos.y = b->p.pos.y + b->p.vel.y;
    return 0;
}

/* 8C0D4BF4: makes a rising wisp from src (part_b_make, room 8): its step wisp_rise_step, its velocity (0, -0.45, 0),
   its count 0 */
void wisp_rise_make(Sint32 *src)
{
    PartB *b;

    b = part_b_make(src, 8);
    if (b != 0) {
        b->step = wisp_rise_step;
        b->p.vel.x = 0.0f;
        b->p.vel.y = -0.45f;
        b->p.vel.z = 0.0f;
        *(Uint16 *)((Uint8 *)b->extra + 4) = 0;
    }
}

/* 8C0D4C3C: an arc wisp's step: 60 frames waiting; then 90 frames of shots (one every 32, at the ship's angle), its
   sideways speed going up by the extra room's float and its fall by 0.004 a frame; it moves on; returns 1 when its
   culled byte is set */
Sint32 wisp_arc_step(void *work)
{
    PartB *b = work;
    Float *turn = (Float *)b->extra;
    Uint16 *count = (Uint16 *)((Uint8 *)b->extra + 4);
    Uint16 n;
    Sint32 angle;

    if (b->unk_68 == 0) {
        *count = *count + 1;
        if (*count == 60) {
            b->unk_68 = b->unk_68 + 1;
            *count = 0;
        }
    } else if (b->unk_68 == 1) {
        n = *count;
        *count = n + 1;
        if ((n & 31) == 0) {
            angle = aim_angle(2, (Float *)&b->p.pos);
            wisp_aim_a(0.4f, (b->p.hit.team & 1) ? 0x11 : 0x22, &b->p.pos, angle);
        }
        if (*count > 90) {
            b->unk_68 = b->unk_68 + 1;
            *count = 0;
        }
    }
    b->p.vel.x = b->p.vel.x + *turn;
    b->p.vel.y = b->p.vel.y + 0.004f;
    b->p.pos.x = b->p.pos.x + b->p.vel.x;
    b->p.pos.y = b->p.pos.y + b->p.vel.y;
    return b->p.culled != 0;
}

/* 8C0D4D34: makes an arc wisp from src (part_b_make, room 8): its step wisp_arc_step, its velocity (0, -0.6, 0), its
   extra room's float the sideways turn (+0.002, or -0.002 when its x is below 0), its count 0 */
void wisp_arc_make(Sint32 *src)
{
    PartB *b;

    b = part_b_make(src, 8);
    if (b != 0) {
        b->step = wisp_arc_step;
        b->p.vel.x = 0.0f;
        b->p.vel.y = -0.6f;
        b->p.vel.z = 0.0f;
        if (b->p.pos.x < 0.0f) {
            *(Float *)b->extra = -0.002f;
        } else {
            *(Float *)b->extra = 0.002f;
        }
        *(Uint16 *)((Uint8 *)b->extra + 4) = 0;
    }
}
