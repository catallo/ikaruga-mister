/* ribbon.c: a ribbon: a textured strip of up to 32 corners along its points (a work of 0x278 bytes: the points at +0xF0,
   the place of its origin at +0x18, its width at +0x270 and the step it grows by at +0x274), made by ribbon_make and
   drawn by ribbon_draw. */
#include "sdk.h"
#include "task.h"
#include "camera.h"
#include "collide.h"
#include "object.h"
#include "sprite.h"
#include "aim.h"
#include "piece_fx.h"
#include "ribbon.h"

extern Uint8 stage_state_q[];               /* 8C1E7D24: the stage's state (byte 0x2C bit 1: ribbons burst) */
extern Uint8 *ships_q[2];                   /* 8C1E7E88: the ships' work, by player */
extern void power_add(Uint8 pl, Uint8 n);   /* 8C082D78 */
extern Sint32 angle_diff(Uint32 a, Uint16 b);   /* 8C088B00 */

/* 8C0C890C: a ribbon's draw. Its origin (+0x18, +0x1C, and +0x20 less the camera's distance) is the translation; a ribbon
   that is not culled (flag +2 clear, +0x33 set makes it so) and has a hit object (+0 not -1) goes in side 4's hit list. From
   its fifth point (count at +5, 2 corners a point, up to 16 points) the corners are: at each point's place on the
   screen, z 1, u 0 or 0.5 (alternate corners), v the width, which grows by the step after each odd corner; the colour's
   alpha is +6. The ribbon is drawn with its blend (+0x32 bit 1) and the sprite of 0x10C00. */
void ribbon_draw(void *work)
{
    Uint8 *w = work;
    Uint8 verts[32][0x18];
    NJS_POINT3 pt;
    Sint8 n;
    Sint32 count;
    Uint32 flags;
    Uint32 k;
    Float width;

    if (w[2] == 0 && w[0x33] != 0) {
        w[2] = 1;
    }
    njPushMatrixEx();
    njTranslate(0, *(Float *)(w + 0x18), *(Float *)(w + 0x1C),
                *(Float *)(w + 0x20) - (Float)DAT_8c1e7e90->dist);
    if (w[2] == 0 && *(Sint8 *)w != -1) {
        hit_list_add(4, (HitObj *)(w + 0x30));
    }
    njPopMatrixEx();

    n = *(Sint8 *)(w + 5);
    if (n > 1) {
        if ((w[0x32] & 2) == 0) {
            flags = 0x870000;
        } else {
            flags = 0x810000;
        }
        if (n < 16) {
            count = n << 1;
        } else {
            count = 32;
        }
        width = *(Float *)(w + 0x270);
        for (k = 0; (k & 0xFF) < (Uint32)count; k++) {
            Uint8 *v = verts[k];

            njCalcPointEx((NJS_POINT3 *)(w + 0xF0 + 12 * k), &pt);
            njCalcScreen(&pt, (Float *)v, (Float *)(v + 4));
            *(Float *)(v + 8) = 1.0f;
            if ((k & 1) == 0) {
                *(Float *)(v + 0xC) = 0.0f;
            } else {
                *(Float *)(v + 0xC) = 0.5f;
            }
            *(Float *)(v + 0x10) = width;
            *(Uint32 *)(v + 0x14) = (Uint32)w[6] << 24 | 0xFFFFFF;
            if ((k & 1) != 0) {
                width = *(Float *)(w + 0x274) + width;
            }
        }
        draw_blend(flags | 0x1000000);
        sprite_tex(flags | 0x1000000, 0x10C00);
        njDrawTexture2DExStart(1);
        njDrawTexture2DExSetData((NJS_TEXTURE_VTX *)verts, count);
        njDrawTexture2DExEnd();
    }
}

/* the work of a ribbon, as its update uses it (0x278 bytes, its task header before it) */
typedef struct RibbonWork {
    Sint8 target;                   /* +0x00: the ship it steers for (0 or 1), -1 none */
    Uint8 dir;                      /* +0x01: the way it turns: 0 not yet, 1 adds to the heading, 2 subtracts */
    Uint8 state;                    /* +0x02: 0 flying, 1 ended (the head stops), 2 fading */
    Uint8 head;                     /* +0x03: the ring's entry the head is written to (0 to 15) */
    Uint8 delay;                    /* +0x04: frames before it picks its ship (10 at make) */
    Sint8 len;                      /* +0x05: the ring entries the strip uses (up to 16); down at its end */
    Uint8 alpha;                    /* +0x06: the strip's alpha: 0xFF, 0x18 less a frame while it fades */
    Sint8 owner;                    /* +0x07: the player it gives power to when it hits (power_add), -1 none */
    Sint32 turn;                    /* +0x08: its turning speed: 0xB0 at first, up 0xB0 a frame to 0x1000 */
    Sint32 heading;                 /* +0x0C: its direction */
    Sint32 aim;                     /* +0x10: the direction of its ship */
    Float speed;                    /* +0x14: its length of step: up by a quarter while it points at the ship, else down */
    NJS_POINT3 pos;                 /* +0x18: the head */
    NJS_POINT3 vel;                 /* +0x24: how it moved this frame */
    Uint8 unk_30[2];
    Uint8 flags;                    /* +0x32: bit 0 the second player's */
    Uint8 hit;                      /* +0x33: not 0 once it has been hit (bit 0x80: by the wall, bit 8: the second player) */
    Uint8 unk_34[0x3C];
    Float ring[16][2];              /* +0x70: the head's places of the last 16 frames (x, y) */
    NJS_POINT3 pts[32];             /* +0xF0: the strip's corners */
    Float width;                    /* +0x270: the first width */
    Float step;                     /* +0x274: how much the width grows on each corner */
} RibbonWork;

/* 8C0C8AFC: a ribbon's update. At the stage's byte 0x2C bit 1 (a boss's end) a piece bursts from it and it ends (state 1);
   while its delay (10) runs down it waits; then it picks its ship (aim_player_index) and steers: when hit it ends
   (giving the owner 10 power, if it was hit by a ship's shot) or it is let go (target -1) and ends when it leaves the
   screen (x 30, y 40). The heading turns toward the ship's (atan2f of the offset, 10430.381 to the angle) by its turning speed
   (0xB0 more each frame, to 0x1000; or the half of what is left when that is less), the step grows by a quarter to 2.75
   while the heading is within 0x2800 of it and falls to 0.75 otherwise; the head moves by the step turned by the heading,
   and goes in the ring. Ended (state 1) the ring goes back one entry a frame and the length counts down; fading (state 2)
   the alpha falls and the length counts down; then the strip's corners are made along the ring, 1.125 either side of each
   point across its direction (the width and step set from the length), and the ring's entry moves on */
void ribbon_update(void *work)
{
    RibbonWork *w = work;
    Sint32 diff, adiff, n, k, j;
    Uint16 count, idx, i;
    Float vec[3];
    Float px, py;
    Sint32 ang;
    Float sn, cs;

    if (w->state == 0 && (stage_state_q[0x2C] & 2) != 0) {
        piece_spawn((w->flags & 1) == 0 ? 4 : 0, 0, &w->pos, 0.625f, 0.0f);
        w->state = 1;
    }
    if (w->state == 0) {
        if (w->delay == 0) {
            if (w->hit != 0) {
                if ((w->hit & 0x80) == 0) {
                    w->owner = 1 - ((w->hit & 8) == 0);
                    power_add(w->owner, 10);
                    w->state = 1;
                    goto ended;
                }
                w->target = -1;
                w->aim = w->heading;
            }
            if (w->target == -1 && (w->pos.x < -30.0f || w->pos.x > 30.0f || w->pos.y < -40.0f || w->pos.y > 40.0f)) {
                w->state = 1;
                goto ended;
            }
        } else {
            w->delay--;
            if (w->delay == 0) {
                w->target = aim_player_index(&w->pos.x);
                w->dir = 0;
            }
        }
        if (w->target != -1) {
            Uint8 *ship = ships_q[w->target];

            if (ship[3] < 3 && (ship[1] & 8) == 0) {
                w->aim = (Sint32)(atan2f(-(*(Float *)(ship + 0x60) - w->pos.x), *(Float *)(ship + 0x64) - w->pos.y) * 10430.381f);
            } else {
                w->target = -1;
                w->aim = w->heading;
            }
        }
        diff = angle_diff(w->aim, w->heading);
        adiff = diff > 0 ? diff : -diff;
        if (w->dir == 0) {
            w->dir = diff > 0 ? 1 : 2;
            w->turn = 0xB0;
        }
        if (w->turn >= adiff) {
            w->dir = diff > 0 ? 1 : 2;
            if (w->dir == 1) {
                w->heading = w->heading + (adiff >> 1);
            } else {
                w->heading = w->heading - (adiff >> 1);
            }
        } else {
            w->turn = w->turn + 0xB0;
            if (w->turn > 0x1000) {
                w->turn = 0x1000;
            }
            if (w->dir == 1) {
                w->heading = w->heading + w->turn;
            } else {
                w->heading = w->heading - w->turn;
            }
        }
        diff = angle_diff(w->aim, w->heading);
        adiff = diff > 0 ? diff : -diff;
        if (adiff > 0x2800) {
            w->speed = w->speed * 0.925f;
            if (w->speed < 0.75f) {
                w->speed = 0.75f;
            }
        } else {
            w->speed = w->speed * 1.25f;
            if (w->speed > 2.75f) {
                w->speed = 2.75f;
            }
        }
        vec[0] = 0.0f;
        vec[1] = w->speed;
        vec[2] = 0.0f;
        njPushMatrixEx();
        njRotateZ(0, w->heading);
        njCalcPointEx((NJS_POINT3 *)vec, &w->vel);
        njPopMatrixEx();
        w->pos.x = w->pos.x + w->vel.x;
        w->pos.y = w->pos.y + w->vel.y;
        w->ring[w->head][0] = w->pos.x;
        w->ring[w->head][1] = w->pos.y;
    } else {
ended:
        if (w->state == 1) {
            w->head = w->head - 1;
            w->head = w->head & 15;
            if (w->owner != -1) {
                piece_spawn((w->flags & 1) == 0 ? 4 : 0, 0, &w->pos, 0.625f, 0.0f);
            }
            w->len = w->len - 1;
            if (w->len < 2) {
                task_end(w);
                return;
            }
            w->state = 2;
        } else {
            if (w->alpha < 0x18 || (w->len = w->len - 1, w->len < 2)) {
                task_end(w);
                return;
            }
            w->alpha = w->alpha - 0x18;
        }
    }
    if (w->state == 0 && w->len < 16) {
        w->len = w->len + 1;
    }
    if (w->len >= 2) {
        if (w->state == 0) {
            w->width = 0.0f;
            n = w->len;
            if (n < 16) {
                count = n << 1;
                w->step = 1.0f / (Float)(n - 1);
            } else {
                count = 32;
                w->step = 0.06666667f;
            }
        } else {
            w->width = (Float)(16 - w->len) * 0.06666667f;
            count = w->len << 1;
            w->step = (1.0f - w->width) / (Float)(w->len - 1);
        }
        idx = w->head;
        if (count != 0) {
            j = 0;
            k = 0;
            i = 0;
            do {
                if (i == 0) {
                    ang = w->heading + 0x8000;
                } else {
                    ang = (Sint32)(atan2f(-(w->ring[idx][0] - px), w->ring[idx][1] - py) * 10430.381f);
                }
                sn = njSin(ang);
                cs = njCos(ang);
                *(Float *)((Uint8 *)w + 0xF0 + j) = w->ring[idx][0] - cs * 1.125f;
                *(Float *)((Uint8 *)w + 0xF4 + j) = w->ring[idx][1] - sn * 1.125f;
                *(Float *)((Uint8 *)w + 0xFC + k) = w->ring[idx][0] + cs * 1.125f;
                *(Float *)((Uint8 *)w + 0x100 + k) = w->ring[idx][1] + sn * 1.125f;
                px = w->ring[idx][0];
                py = w->ring[idx][1];
                idx = (idx - 1) & 15;
                i += 2;
                j += 24;
                k += 24;
            } while (i < count);
        }
    }
    if (w->state == 0) {
        w->head = w->head + 1;
        w->head = w->head & 15;
    }
}

/* 8C0C9074: makes a ribbon: a task of 0x278 bytes (update 8C0C8AFC, draw ribbon_draw, list 4) at origin (3 floats), its
   step (+0xC and +0x10) and its width (+0x14); a hit object of team (+0x30, 10 hit points, power 10); its first point (count
   1 at +3) is the origin, and the 16 corners at +0xF8 are set to the camera's distance behind (negated) */
void ribbon_make(Sint32 team, Float *origin, Sint32 step, Float width)
{
    Uint8 *w = task_create(ribbon_update, ribbon_draw, 0x278, 4);

    if (w != 0) {
        Float behind;
        Sint32 i;

        *(Float *)(w + 0x18) = origin[0];
        *(Float *)(w + 0x1C) = origin[1];
        *(Float *)(w + 0x20) = origin[2];
        *(Sint8 *)w = -1;
        w[7] = 0xFF;
        *(Float *)(w + 0x14) = width;
        *(Sint32 *)(w + 0xC) = step;
        *(Sint32 *)(w + 0x10) = step;
        w[1] = 0;
        w[2] = 0;
        obj_init((HitObj *)(w + 0x30), team, 10, 10, (HitPart *)0x8C114600, (HitPart *)0x8C114600);
        *(Sint32 *)(w + 8) = 0xB0;
        w[3] = 0;
        w[5] = 0;
        w[4] = 10;
        behind = (Float)-DAT_8c1e7e90->dist;
        for (i = 0; i < 16; i++) {
            *(Float *)(w + 0xF8 + 0x18 * i) = behind;
            *(Float *)(w + 0xF8 + 0x18 * i + 0xC) = behind;
        }
        *(Float *)(w + 0x70 + 8 * w[3]) = *(Float *)(w + 0x18);
        *(Float *)(w + 0x74 + 8 * w[3]) = *(Float *)(w + 0x1C);
        *(Float *)(w + 0x2C) = 0.0f;
        *(Float *)(w + 0x28) = 0.0f;
        *(Float *)(w + 0x24) = 0.0f;
        w[6] = 0xFF;
        w[3] = w[3] + 1;
    }
}
