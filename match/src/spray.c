/* spray.c: the sprays of a kill: piece_burst throws n pieces of debris from a place (in a spread of places, flying
   out in a direction turned toward the ship that is on the object's side, at a speed); kill_fx and kill_fx_b are an
   enemy's kill: the chain, its bullets (FUN_8c090394), its pieces, and a ring of bullets */
#include "sdk.h"
#include "ikmath.h"
#include "camera.h"
#include "sprite.h"
#include "spray.h"
#include "bullet.h"
#include "debris.h"

extern Uint8 DAT_8c174e18;                          /* 8C174E18: the difficulty (0 normal, 1 and 2 hard) */
extern void *ships_q[2];                            /* 8C1E7E88: the ships' work by player */
extern Float rand_f(void);                          /* 8C07954C */
extern Uint8 DAT_8c1e7d2e[2];                       /* 8C1E7D2E: a stage byte per side (its low nibble) */
extern void chain_add(Uint8 pl, Uint8 colour, NJS_POINT3 *pos);                  /* 8C082CA0 */
extern void FUN_8c090394(Float speed, Uint32 flags, NJS_POINT3 *pos, Uint32 arg, Uint32 mask);  /* the kill's bullets */

/* 8C0901B4: on difficulty 1 and 2 only (none on 0): n pieces of debris (debris_create, the kind from obj's bits) at
   places spread by spread around pos, each flying out from the place in the direction (reach) turned toward the ship
   on obj's side, with its speed. On 1 only when the object's two sides are alike; on 2 half of them, and reach 0.75,
   when they are not */
void piece_burst(Float spread, Uint8 *obj, NJS_POINT3 *pos, Uint32 n, Float reach, Float speed)
{
    Uint8 b1;
    Uint8 b2;
    Uint32 kind;
    Uint32 i;
    Uint8 side;
    Float ang;
    NJS_POINT3 place;
    NJS_POINT3 vel;
    NJS_POINT3 base;
    NJS_POINT3 turn;

    b1 = obj[2] & 3;
    b2 = obj[3] & 3;
    if (DAT_8c174e18 == 0) {
        return;
    }
    if (DAT_8c174e18 == 1) {
        if (b1 != b2) {
            return;
        }
    } else if (DAT_8c174e18 == 2 && b1 != b2) {
        n = n >> 1;
        reach = reach * 0.75f;
    }
    kind = (b1 & 1) == 0 ? 0x22 : 0x11;
    side = (obj[3] & 8) != 0;
    ang = atan2f(pos->x - *(Float *)((Uint8 *)ships_q[side] + 0x60),
                 *(Float *)((Uint8 *)ships_q[side] + 0x64) - pos->y);
    njPushMatrixEx();
    turn.x = 0.0f;
    turn.y = reach;
    turn.z = 0.0f;
    njRotateZ(0, (Angle)(ang * 10430.381f));
    njCalcPointEx(&turn, &base);
    njPopMatrixEx();
    place.z = 0.0f;
    vel.z = 0.0f;
    for (i = 0; i < n; i++) {
        place.x = spread * rand_f() + pos->x;
        place.y = spread * rand_f() + pos->y;
        vel.x = base.x + speed * rand_f();
        vel.y = base.y + speed * rand_f();
        if (place.x > 30.0f) {
            place.x = 30.0f;
        } else if (place.x < -30.0f) {
            place.x = -30.0f;
        }
        if (place.y > 40.0f) {
            place.y = 40.0f;
        } else if (place.y < -40.0f) {
            place.y = -40.0f;
        }
        debris_create(kind, &place, &vel);
    }
}

/* 8C0904D0: an enemy's kill: its chain (chain_add, on the object's side and colour), its bullets (FUN_8c090394 with
   flags, the place and arg, at speed), and its pieces (piece_burst, n of them) */
void kill_fx(Uint32 flags, Uint8 *obj, NJS_POINT3 *pos, Uint32 arg, Float speed, Uint32 n)
{
    Uint8 side;

    side = (obj[3] & 8) != 0;
    chain_add(side, obj[2] & 3, pos);
    if ((DAT_8c1e7d2e[side] & 0xF) == 2) {
        flags = flags & 0xFFFFFFBF;
    }
    FUN_8c090394(speed, flags, pos, arg, 0x3FFF);
    piece_burst(2.0f, obj, pos, n, 0.75f, 0.125f);
}

/* 8C090568: a kill's effects with a ring of bullets (bullet_burst_b: 8 of them at speed), the pieces at 2.5 times
   the speed plus 2, and the chain */
void kill_fx_b(Uint32 unused, Uint8 *obj, NJS_POINT3 *pos, NJS_POINT3 *vel, Float speed, Uint32 n)
{
    Uint8 side;

    bullet_burst_b(pos, vel, 8, speed, speed);
    piece_burst(speed * 2.5f + 2.0f, obj, pos, n, 0.75f, 0.25f);
    side = (obj[3] & 8) != 0;
    chain_add(side, obj[2] & 3, pos);
}
