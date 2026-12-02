/* ship_fx.c: the effects that go with a ship: the glow that drifts from it (glow_*), the charge that gathers at
   it (charge_*) and the ring (ring_*). Their creators take the player; each reads its ship from DAT_8c1e7e88 */
#include "sdk.h"
#include "task.h"
#include "script.h"
#include "sprite.h"
#include "ship_fx.h"

extern unsigned short rand16(void);   /* 8C079530 (rand.c) */

#define SHIP_BYTE(s, off) (((Uint8 *)(s))[off])    /* a ship's bytes the file does not name yet (+0x00 .. +0x06) */

/* 8C089860: a glow for the ship, drifting to side (task 8C08976C/8C0896A8, work 0x20, list 4) */
void glow_create(Sint32 player, Sint32 side)
{
    ShipGlow *g;
    StageShip *s;
    Uint32 bits;

    g = task_create(glow_update, glow_draw, 0x20, 4);
    if (g != 0) {
        g->player = player;
        g->side = side;
        bits = SHIP_BYTE(DAT_8c1e7e88[player], 6) == 0 ? 0x870000 : 0x840000;
        g->flags = 0x21000002 | bits;
        s = DAT_8c1e7e88[player];
        g->z = s->pos.z;
        g->angle = 0;
        g->frames = 0;
        g->alpha = 0xFF;
        g->phase = 0;
    }
}

/* 8C08976C: the glow's update: starts at scale 1.85, shrinks to 0.3, then fades (the frame it is 0x20 down it
   ends); it stays by the ship's side, and its angle is picked every other frame */
void glow_update(void *work)
{
    ShipGlow *g = work;
    StageShip *s;

    if (g->phase == 0) {
        g->scale = 1.85f;
        g->phase++;
    } else if (g->phase == 1) {
        g->scale -= 0.15f;
        if (g->scale <= 0.3f) {
            g->scale = 0.3f;
            g->phase++;
        }
    } else if (g->phase == 2) {
        if (g->alpha < 0x20) {
            task_end(g);
            return;
        }
        g->alpha -= 0x20;
    }
    s = DAT_8c1e7e88[g->player];
    g->x = s->pos.x + (g->side == 0 ? -1.75f : 1.75f);
    g->y = s->pos.y - 0.25f;
    if (g->frames & 1) {
        g->angle = rand16();
    }
    g->frames++;
}

/* 8C0896A8: draws the glow: its two sprites (0x10900 at twice the scale, 0x10800 turning, 1.25 times) at the
   ship's place, in front of the camera's distance */
void glow_draw(void *work)
{
    ShipGlow *g = work;
    NJS_POINT2 sc;

    njPushMatrixEx();
    njTranslate(0, g->x, g->y, g->z - (Float)DAT_8c1e7e90->dist);
    ((Uint8 *)&draw_color_a)[3] = g->alpha;
    sc.x = g->scale * 2.0f;
    sc.y = sc.x;
    sprite_draw_here_z(1.0001f, g->flags, 0x10900, &sc, 0);
    sc.x = g->scale * 1.25f;
    sc.y = sc.x;
    sprite_draw_here_z(1.0001f, g->flags, 0x10800, &sc, g->angle);
    njPopMatrixEx();
}

/* 8C089AC4: a charge for the ship (task 8C0899B8/8C0898E8, work 0x18, list 2) */
void charge_create(Sint32 player)
{
    ShipCharge *c;

    c = task_create(charge_update, charge_draw, 0x18, 2);
    if (c != 0) {
        c->player = player;
        c->state = 0;
        c->flag = 0;
        c->phase = 0;
        c->alpha = 0;
        c->flags = 0x21000000 | (SHIP_BYTE(DAT_8c1e7e88[player], 6) == 0 ? 0x870000 : 0x840000);
    }
}

/* 8C0899B8: the charge's update: while the ship is alive (its status bytes 0 and 1: bit 2 ends it) it gathers
   and follows the ship; state 0 becomes 1 when the ship's flag 0x20 is set, and state 1 ends it when spent */
void charge_update(void *work)
{
    ShipCharge *c = work;
    StageShip *s;
    Uint8 bits;

    s = DAT_8c1e7e88[c->player];
    bits = SHIP_BYTE(s, 1) | SHIP_BYTE(s, 0);
    if (bits & 4) {
        task_end(c);
        return;
    }
    if (c->state == 0) {
        if (c->flag == 0) {
            if ((bits & 0x20) == 0) {
                c->flag = 1;
            }
        } else if (bits & 0x20) {
            c->state = 1;
        }
        if (c->phase < 0x2800) {
            c->phase += 0x200;
        }
        if (c->alpha < 100) {
            c->alpha += 10;
        }
    } else if (c->state == 1) {
        if (c->alpha < 0x0D) {
            task_end(c);
            return;
        }
        c->alpha -= 0x0C;
        c->phase += 0x300;
        if (c->phase > 0x3FFF) {
            task_end(c);
            return;
        }
    }
    c->x = s->pos.x;
    c->y = s->pos.y - 0.5f;
    c->z = s->pos.z;
}

/* 8C0898E8: draws the charge: a sprite (0x10901) at a scale that swells with its phase, nearer the camera
   when the ship's flag 1 (at 0x18) is set */
void charge_draw(void *work)
{
    ShipCharge *c = work;
    NJS_POINT2 sc;
    Float k;

    njPushMatrixEx();
    njTranslate(0, c->x, c->y, c->z - (Float)DAT_8c1e7e90->dist);
    k = njSin(c->phase) * 1.8f;
    sc.x = k;
    sc.y = k;
    ((Uint8 *)&draw_color_a)[3] = c->alpha;
    if ((*(Uint16 *)((Uint8 *)DAT_8c1e7e88[c->player] + 0x18) & 1) == 0) {
        sprite_draw_here(c->flags, 0x10901, &sc, 0);
    } else {
        sprite_draw_here_nearer(20.0f, c->flags, 0x10901, &sc, 0);
    }
    njPopMatrixEx();
}

/* 8C089C7C: a ring for the ship (task 8C089BD8/8C089B2C, work 0x18, list 2) */
void ring_create(Sint32 player)
{
    ShipRing *r;
    StageShip *s;

    r = task_create(ring_update, ring_draw, 0x18, 2);
    if (r != 0) {
        r->player = player;
        r->phase = 0;
        r->flags = 0x21000000 | (SHIP_BYTE(DAT_8c1e7e88[player], 6) == 0 ? 0x870000 : 0x840000);
        s = DAT_8c1e7e88[player];
        r->x = s->pos.x;
        r->y = s->pos.y - 0.5f;
        r->z = s->pos.z - 0.001f;
    }
}

/* 8C089BD8: the ring's update: its phase goes up by 0x200 a frame, it follows the ship, and ends when the ship's
   status bit 2 is set or the phase reaches 0x4000 */
void ring_update(void *work)
{
    ShipRing *r = work;
    StageShip *s;

    s = DAT_8c1e7e88[r->player];
    if ((SHIP_BYTE(s, 1) | SHIP_BYTE(s, 0)) & 4) {
        task_end(r);
        return;
    }
    r->phase += 0x200;
    if (r->phase < 0x4000) {
        r->x = s->pos.x;
        r->y = s->pos.y - 0.5f;
        r->z = s->pos.z - 0.001f;
    } else {
        task_end(r);
    }
}

/* 8C089B2C: draws the ring: its sprite (0x10901) at a scale that opens and closes with the phase, its alpha
   the phase / 64 (at most 0x50) */
void ring_draw(void *work)
{
    ShipRing *r = work;
    NJS_POINT2 sc;
    Sint32 a;

    njPushMatrixEx();
    njTranslate(0, r->x, r->y, r->z - (Float)DAT_8c1e7e90->dist);
    sc.x = 2.5f - njSin(r->phase) * 2.5f;
    sc.y = sc.x;
    a = r->phase >> 6;
    ((Uint8 *)&draw_color_a)[3] = (Uint8)a;
    if ((a & 0xFF) > 0x50) {
        ((Uint8 *)&draw_color_a)[3] = 0x50;
    }
    sprite_draw_here(r->flags, 0x10901, &sc, 0);
    njPopMatrixEx();
}
