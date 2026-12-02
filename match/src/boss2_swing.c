/* boss2_swing.c: a swinging piece of the second boss's wave. boss2_swing_make makes a part (part_a_make, 0x18 bytes of
   track at its extra) from the spec and sets it up (boss2_swing_init): it swings across on a circle about its centre
   (the spec's +0x18, radius +0x1C) with its angle (+0x39 << 8) turning by its spin (+0x3A << 8), and falls by +0x20 a
   frame (boss2_swing_update). Its turn about Y follows its speed across. It ends once it is below -37.5 and its part
   was not drawn. */
#include "sdk.h"
#include "part.h"
#include "boss2_swing.h"

/* 8C0AAACC: the piece's update: it swings (x = centre + radius * sin(angle)) and falls; its velocity is its move; ends
   (returns 1) below -37.5 once it is not drawn, else returns 0 */
Sint32 boss2_swing_update(void *work)
{
    PartA *a = work;
    Part *p = work;
    Boss2SwingTrack *e = a->extra;

    p->vel.x = p->pos.x;
    p->vel.y = p->pos.y;
    p->vel.z = p->pos.z;
    e->angle = e->angle + e->spin;
    e->clock = e->clock + e->spin;
    if (e->clock >= 0x8000) {
        e->clock = 0;
        e->angle = e->angle & 0xFF00;
    }
    p->pos.x = e->radius * njSin(e->angle) + e->cx;
    p->pos.y = p->pos.y + e->fall;
    if (-37.5f <= p->pos.y || p->culled == 0) {
        p->vel.x = p->pos.x - p->vel.x;
        p->vel.y = p->pos.y - p->vel.y;
        p->vel.z = p->pos.z - p->vel.z;
        p->rot_y = (Angle)(-p->vel.x * 4096.0f + 32768.0f);
        return 0;
    }
    return 1;
}

/* 8C0AABC4: sets a swinging piece up from the spec: no velocity, its update, its track (centre, radius, fall, angle, spin,
   the clock at 0), and its place: across by the swing, up by the fall */
void boss2_swing_init(PartA *w, Sint32 *spec)
{
    Uint8 *s = (Uint8 *)spec;
    Part *p = (Part *)w;
    Boss2SwingTrack *e = w->extra;

    p->vel.x = 0.0f;
    p->vel.y = 0.0f;
    p->vel.z = 0.0f;
    w->step = boss2_swing_update;
    e->cx = *(Float *)(s + 0x18);
    e->radius = *(Float *)(s + 0x1C);
    e->fall = *(Float *)(s + 0x20);
    e->angle = s[0x39] << 8;
    e->spin = s[0x3A] << 8;
    e->clock = 0;
    p->pos.x = e->radius * njSin(e->angle) + e->cx;
    p->pos.y = p->pos.y + e->fall;
}

/* 8C0AAC5C: makes a swinging piece from the spec (part_a_make with 0x18 bytes of track); returns it (0 when there is no
   room) */
PartA *boss2_swing_make(Sint32 *spec)
{
    PartA *w = part_a_make(spec, 0x18);

    if (w != 0) {
        boss2_swing_init(w, spec);
    }
    return w;
}
