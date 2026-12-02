/* spread_ship.c: the pair of ship copies of the spread (spread_ship.h): each ship's model drawn at its own place and
   angles, blended from the start to the target while the time is under 0x8000 (aim_lerp), and at the target after */
#include "sdk.h"
#include "ikmath.h"
#include "player_update.h"
#include "aim.h"
#include "spread_ship.h"

extern void player_model_draw(Player *p);       /* 8C086B5C: the ship's model, glow, and its parts */

/* 8C0C087C: ship i's model at its place (its z less the camera's distance) and its three angles, into the matrix kept
   in the spread's work; the model is drawn when the part is on, the ship is in view (state below 3) and its flag 4 is set */
void spread_ship_part_draw(Uint32 i, SpreadShip *w)
{
    Player *s;

    if (w->on[i] >= 0) {
        njPushMatrixEx();
        njTranslate(0, w->pos[i].x, w->pos[i].y,
                    w->pos[i].z - (Float)*(Sint32 *)((Uint8 *)DAT_8c1e7e90 + 8));
        njRotateX(0, w->ang[i][0]);
        njRotateY(0, w->ang[i][1]);
        njRotateZ(0, w->ang[i][2]);
        njGetMatrix((NJS_MATRIX *)w->mat[i]);
        s = ships_q[i];
        if (((Uint8 *)s)[3] < 3 && (((Uint8 *)s)[0] & 4) != 0) {
            player_model_draw(s);
        }
        njPopMatrixEx();
    }
}

/* 8C0C0964: the spread's task draw: both ships' parts */
void spread_ship_draw(SpreadShip *w)
{
    spread_ship_part_draw(0, w);
    spread_ship_part_draw(1, w);
}

/* 8C0C0984: ship i's place and angles, for the time: below 0x8000 the place is the aim_lerp of its start and target, and
   the angles of its start and target as floats (the place out of the lerp, the angles back to ints); at 0x8000 and above
   they are the target's. Does nothing when the part is off */
void spread_ship_blend(Uint32 i, SpreadShip *w)
{
    Float ia[3], ib[3], ang[3];

    if (w->on[i] >= 0) {
        if (w->time < 0x8000) {
            ia[0] = (Float)w->start_ang[i][0];
            ia[1] = (Float)w->start_ang[i][1];
            ia[2] = (Float)w->start_ang[i][2];
            ib[0] = (Float)w->target_ang[i][0];
            ib[1] = (Float)w->target_ang[i][1];
            ib[2] = (Float)w->target_ang[i][2];
            aim_lerp((Float *)&w->pos[i], (Float *)&w->start[i], (Float *)&w->target[i], w->time);
            aim_lerp(ang, ia, ib, w->time);
            w->ang[i][0] = (Sint32)ang[0];
            w->ang[i][1] = (Sint32)ang[1];
            w->ang[i][2] = (Sint32)ang[2];
        } else {
            w->pos[i] = w->target[i];
            w->ang[i][0] = w->target_ang[i][0];
            w->ang[i][1] = w->target_ang[i][1];
            w->ang[i][2] = w->target_ang[i][2];
        }
    }
}

/* 8C0C0B04: the spread's step: both ships are blended; it returns 1 when the time is 0x8000 or more (the end) */
Sint32 spread_ship_step(SpreadShip *w)
{
    spread_ship_blend(0, w);
    spread_ship_blend(1, w);
    return w->time >= 0x8000;
}

extern Float DAT_8c0f6cd4[6];                  /* 8C0F6CD4: the target places of the two states: on 0 (10.75, 22.5, 10), on 1 (22.5, 19.6, -14.5) */
extern Sint32 DAT_8c0f6cec[6];                 /* 8C0F6CEC: the target angles: on 0 (0, 0, -0x20000), on 1 (0, 0, 0x20000) */

/* 8C0C0CA8: ship i's set-up. When its part is on (on 0 or 1) its two flares are made at its matrix (glow 0.0275, hold 45 when
   on is 0, else 15; flags i << 7 and that | 1); its place and angles are the ship's (the x angle plus 0x4000), its start is
   the same; its target place and angles come from the tables by on. The ship's flags0 bit 4 is set in any case */
void spread_ship_setup(Uint32 i, SpreadShip *w)
{
    Uint8 k = i & 0xff;
    Player *p = ships_q[k];
    Sint32 st;
    Sint32 hold;

    if (w->on[k] >= 0) {
        st = w->on[k];
        hold = st == 0 ? 45 : 15;
        w->flare_a[k] = flare_create(0.0275f, w, w->mat[k], k << 7, hold);
        w->flare_b[k] = flare_create(0.0275f, w, w->mat[k], (k << 7) | 1, hold);
        w->pos[k].x = p->pos[0];
        w->pos[k].y = p->pos[1];
        w->pos[k].z = p->pos[2];
        w->ang[k][0] = p->unk_80[1] + 0x4000;
        w->ang[k][1] = p->unk_80[2];
        w->ang[k][2] = p->heading;
        w->start[k] = w->pos[k];
        w->start_ang[k][0] = w->ang[k][0];
        w->start_ang[k][1] = w->ang[k][1];
        w->start_ang[k][2] = w->ang[k][2];
        w->target[k].x = DAT_8c0f6cd4[st * 3];
        w->target[k].y = DAT_8c0f6cd4[st * 3 + 1];
        w->target[k].z = DAT_8c0f6cd4[st * 3 + 2];
        w->target_ang[k][0] = DAT_8c0f6cec[st * 3];
        w->target_ang[k][1] = DAT_8c0f6cec[st * 3 + 1];
        w->target_ang[k][2] = DAT_8c0f6cec[st * 3 + 2];
    }
    p->flags0 = p->flags0 | 4;
}
