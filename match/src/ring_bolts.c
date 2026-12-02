/* ring_bolts.c: a ring of bolts that turns (ring_bolts.h): set up on its first frame, then every four frames up to frame
   1141 it fires its ring: each bolt on the circle about its centre (5 out) is aimed by the bolt's speed, two bolts at
   each place (their angles mirrored). */
#include "sdk.h"
#include "ikmath.h"
#include "bolt.h"
#include "ring_bolts.h"

extern Sint32 rand16(void);                         /* 8C079530 */
extern Sint32 __l_divs(Sint32 a, Sint32 b);         /* the compiler's signed divide */

/* 8C0CA678: a ring of bolts' update: the start (state 0 to 1): the spin +-0x1000 divided by the count, mul 0.025, add 0.425;
   then (state 1) on frames up to 1141 divisible by four, the ring fires: for each of the count bolts, the bolt at the
   angle, and one at the mirrored angle (minus the angle and the spin); the angle goes on by the spin; the phase goes up
   by one, and at zero the mul falls by 0.0005 (to 0) and the add rises by 0.005 (to 0.575). The frame counter goes up */
void ring_bolts_update(RingBolts *r)
{
    NJS_POINT3 out;
    Sint32 a;
    Sint32 step;
    Sint32 i;
    Float speed;

    if (r->state == 0) {
        r->count = 8;
        r->phase = 0;
        if ((rand16() & 1) == 0) {
            r->angle = -0x1000;
            r->spin = __l_divs(-0x1000, r->count);
        } else {
            r->angle = 0x1000;
            r->spin = __l_divs(0x1000, r->count);
        }
        r->mul = 0.025f;
        r->add = 0.425f;
        r->state = r->state + 1;
    } else if (r->state != 1) {
        return;
    }
    if (r->frames <= 0x475 && (r->frames & 3) == 0) {
        a = r->angle;
        step = __l_divs(0x10000, r->count);
        for (i = 0; i < r->count; i++) {
            speed = (Float)r->phase * r->mul * 2.0f + r->add;
            polar_point(5.0f, a, &out);
            out.x = r->x + out.x;
            out.y = r->y + out.y;
            out.z = 1.0004f;
            bolt_aim_b(speed, 0x22, &out, a);
            polar_point(5.0f, -(a + r->spin), &out);
            out.x = r->x + out.x;
            out.y = r->y + out.y;
            out.z = 1.0004f;
            bolt_aim_b(speed, 0x11, &out, -(a + r->spin));
            a = a + step;
        }
        r->angle = r->angle + r->spin;
        r->phase = (r->phase + 1) & 3;
        if (r->phase == 0) {
            if (0.0f < r->mul) {
                r->mul = r->mul - 0.0005f;
                if (r->mul < 0.0f) {
                    r->mul = 0.0f;
                }
            }
            if (r->add < 0.575f) {
                r->add = r->add + 0.005f;
                if (0.575f < r->add) {
                    r->add = 0.575f;
                }
            }
        }
    }
    r->frames = r->frames + 1;
}
