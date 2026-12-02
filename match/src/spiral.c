/* spiral.c: the spiral arms. A work with its path at +0x78 (a struct: the centre's place at +0x0C and +0x10, the
   z at +0x14, the angle at +0x08 and the radius at +0x18) is placed on it by spiral_point. */
#include "sdk.h"
#include "spiral.h"
#include "wisp.h"

extern void *part_b_make(Uint8 *spec, Uint32 extra);   /* 8C09419C: a family task, its work (src, extra size) */

/* 8C0A9A24: places a work on its path: its x and y are the centre's plus the radius times the angle's sine and
   cosine (njSin, njCos); its z is the path's */
void spiral_point(void *work)
{
    Uint8 *w = work;
    Uint8 *o = *(Uint8 **)(w + 0x78);
    Float s = njSin(*(Angle *)(o + 8));
    Float c = njCos(*(Angle *)(o + 8));

    *(Float *)(w + 4) = *(Float *)(o + 0x18) * s + *(Float *)(o + 0xC);
    *(Float *)(w + 8) = *(Float *)(o + 0x18) * c + *(Float *)(o + 0x10);
    *(Float *)(w + 0xC) = *(Float *)(o + 0x14);
}

/* 8C0A9A84: a spiral arm's update. State 0: while the path's z is zero, its counter runs (a wisp every 8 steps,
   of kind 0x22 or 0x11 by the side, three times, then the path's second phase; the counter ends at 0x80), and
   when the source's byte is set the state moves to 1 with the speed at zero. State 1: it returns 1 once the
   arm's first byte is set, and otherwise its speed grows to 0.5 and it falls. Both: the path's angle turns and
   the arm is placed on it, moving from its last place (its speed is the difference). */
Sint32 spiral_update(void *work)
{
    Uint8 *w = work;
    Uint8 *o = *(Uint8 **)(w + 0x78);

    if (w[0x68] == 0) {
        if (*(Float *)(o + 0x14) == 0.0f) {
            if (o[0] == 0) {
                Sint16 n = *(Sint16 *)(o + 2) + 1;

                *(Sint16 *)(o + 2) = n;
                if (n == 0x80) {
                    o[0] = 1;
                    o[2] = 0;
                    o[3] = 0;
                }
            } else {
                Uint16 n = *(Uint16 *)(o + 2);

                *(Uint16 *)(o + 2) = n + 1;
                if ((n & 7) == 0) {
                    Uint8 c = o[1];

                    wisp_aim_a(0.35f, (w[0x2a] & 1) ? 0x11 : 0x22, (NJS_POINT3 *)(w + 4), 0x8000);
                    o[1] = c + 1;
                    if (o[1] == 3) {
                        o[0] = 0;
                        o[1] = 0;
                        *(Sint16 *)(o + 2) = 0;
                    }
                }
            }
        }
        {
            Uint8 *src = *(Uint8 **)(o + 4);

            if (src[-0x17] == 0) {
                *(Float *)(o + 0xC) = *(Float *)(src + 4);
                *(Float *)(o + 0x10) = *(Float *)(src + 8);
                *(Float *)(o + 0x14) = *(Float *)(src + 0xC);
            } else {
                *(Float *)(o + 0x1C) = 0.0f;
                w[0x68] = w[0x68] + 1;
            }
        }
    } else if (w[0x68] == 1) {
        if (w[0] != 0) {
            return 1;
        }
        if (*(Float *)(o + 0x1C) < 0.5f) {
            *(Float *)(o + 0x1C) = *(Float *)(o + 0x1C) + 0.005f;
        }
        *(Float *)(o + 0x10) = *(Float *)(o + 0x10) + *(Float *)(o + 0x1C);
    }
    if ((w[0x2a] & 1) == 0) {
        *(Sint32 *)(o + 8) = *(Sint32 *)(o + 8) - 0xC0;
    } else {
        *(Sint32 *)(o + 8) = *(Sint32 *)(o + 8) + 0xC0;
    }
    *(Float *)(w + 0x10) = *(Float *)(w + 4);
    *(Float *)(w + 0x14) = *(Float *)(w + 8);
    spiral_point(w);
    *(Float *)(w + 0x10) = *(Float *)(w + 4) - *(Float *)(w + 0x10);
    *(Float *)(w + 0x14) = *(Float *)(w + 8) - *(Float *)(w + 0x14);
    return 0;
}

/* 8C0A9C1C: makes a spiral arm (task spiral_update, a part_b_make of 0x20 bytes) at the source's place: the path's
   centre is the source's place (+4, +8, +C of it), its angle the given one, its radius 12, its spin the given one;
   the arm starts at zero and is placed on its path (spiral_point) */
void spiral_make(Uint8 side, Uint8 *src, Sint32 angle, Sint16 spin)
{
    Uint8 spec[0x40];
    Uint8 *w;

    *(Float *)(spec + 8) = 0.0f;
    *(Float *)(spec + 4) = 0.0f;
    *(Float *)(spec + 0) = 0.0f;
    *(Uint32 *)(spec + 0x14) = 0;
    *(Uint32 *)(spec + 0x10) = 0;
    *(Uint32 *)(spec + 0xC) = 0;
    spec[0x38] = side;
    w = part_b_make(spec, 0x20);
    if (w != 0) {
        Uint8 *path;

        *(void (**)(void *))(w + 0x74) = (void (*)(void *))spiral_update;
        path = *(Uint8 **)(w + 0x78);
        *(Uint8 **)(path + 4) = src;
        *(Uint32 *)(path + 0xC) = *(Uint32 *)(*(Uint8 **)(path + 4) + 4);
        *(Uint32 *)(path + 0x10) = *(Uint32 *)(*(Uint8 **)(path + 4) + 8);
        *(Uint32 *)(path + 0x14) = *(Uint32 *)(*(Uint8 **)(path + 4) + 0xC);
        spiral_point(w);
        *(Float *)(w + 0x18) = 0.0f;
        *(Sint32 *)(path + 8) = angle;
        *(Float *)(path + 0x18) = 12.0f;
        *(Sint16 *)(path + 2) = spin;
        path[0] = 0;
        path[1] = 0;
    }
}
