/* ring_part.c: the object that carries a ring: its init makes two orbits (orbit_make) of its kind; its start makes a
   ring (orbit_ring_create) from a start at height 25 and an end at -60, and sets its update (ring_part_beam). Its
   two updates: ring_part_burst (flies to the ring's place, shoots, then climbs away) and ring_part_beam. */
#include "sdk.h"
#include "task.h"
#include "sound.h"
#include "wisp.h"
#include "bolt.h"
#include "piece_fx.h"
#include "orbit_ring.h"
#include "ring_part.h"

extern void *memset(void *dst, Sint32 c, Uint32 n);   /* 8C075020: the SDK's memset */
extern void orbit_make(Uint8 kind, void *parent, Sint32 angle);   /* 8C09780C (orbit.c) */
extern Sint32 rand16(void);                            /* 8C079530 */
extern Float stage_pos;                                /* 8C1E7D64: the stage's position */
extern void lbeam_make_full(Uint8 side, void *owner, NJS_POINT3 *pos, Sint32 *angle, Uint8 *stop);   /* 8C093B60 */

/* 8C0E1558: sixteen-byte entries: a point (turned to the object's place by njCalcPointEx) and an angle */
typedef struct RingSpot {
    NJS_POINT3 p;
    Sint32 ang;
} RingSpot;
extern RingSpot DAT_8c0e1558[];

/* 8C096458: the update of the object that waits at the ring's start (ring_part_init sets it). States: 0 and 1 move it
   along the turn from its start to the ring's place (the place is a blend by (1 + cos) / 2; in the second half of the
   way the x and z come late); 2 waits +0xB9 and 64 frames; 3 for 192 frames: at 0, 64 (and every 64 up to 64) it
   shoots wisps and pieces from its fifteen places and makes the sound 18, from 160 it shoots the four bolts every
   fourth frame with the beam's length 1 (sound 0x103 at 160), after 192 it spreads four pieces and goes on to state
   4 if the stage is past 2000 (else back to 2); 4 climbs: its speed rises up to 0.25, it leans (rot_z) and moves out
   in x, then it ends once its model is done. */
void ring_part_burst(void *obj)
{
    RingPart *o = obj;
    Float f, g, h, size;
    Sint32 off;
    Uint32 t;
    Uint8 i, flags;
    NJS_POINT3 tmp;

    switch (o->state) {
    case 0:
        o->timer = 0;
        o->turn = 0;
        o->state = o->state + 1;
    case 1:
        o->turn = o->turn + o->step;
        if (o->turn < 0x8001) {
            f = (njCos(o->turn) + 1.0f) * 0.5f;
            o->pos.y = o->ring[1] * f + o->start.y * (1.0f - f);
            if (o->turn > 0x4000) {
                if (o->speed < 0x20) {
                    o->speed = o->speed + 1;
                }
                f = (njCos((o->turn - 0x4000) * 2) + 1.0f) * 0.5f;
                h = 1.0f - f;
            } else {
                f = 1.0f;
                h = 0.0f;
            }
            o->pos.x = o->ring[0] * f + o->start.x * h;
            o->pos.z = o->ring[2] * f + o->start.z * h;
        } else {
            o->pos.x = o->start.x;
            o->pos.y = o->start.y;
            o->pos.z = o->start.z;
            o->timer = o->hold;
            o->sub = 0;
            o->state = 2;
        }
        break;
    case 2:
        if (o->speed < 0x20) {
            o->speed = o->speed + 1;
        }
        t = o->timer;
        o->timer = t + 1;
        if (t > 0x40) {
            o->state = o->state + 1;
            o->timer = 0;
        }
        break;
    case 3:
        t = o->timer;
        if (t < 0xC0) {
            if (t < 0x41) {
                if ((t & 0x3F) == 0) {
                    flags = (o->kind & 1) ? 7 : 4;
                    i = 4;
                    do {
                        wisp_aim_b(0.45f, (o->kind & 1) ? 0x11 : 0x22, &o->arm[i], DAT_8c0e1558[i].ang + o->rot_y);
                        piece_spawn(flags, o, &o->arm[i], 0.15f, 0.0f);
                        i = i + 1;
                    } while (i < 19);
                    snd_shot_play(&o->pos, 18);
                }
            } else if (o->speed > 0) {
                o->speed = o->speed - 1;
            }
            if (o->timer >= 0xA0) {
                o->length = 1.0f;
                if ((o->timer & 1) == 0) {
                    o->angle = rand16();
                }
                if (o->timer == 0xA0) {
                    snd_shot_play(&o->pos, 0x103);
                }
                if ((o->timer & 3) == 0) {
                    f = (Float)((o->timer - 0xA0) >> 2);
                    off = ((Sint32)f - 4) * 0x200;
                    size = f * 0.075f + 0.3f;
                    flags = (o->kind & 1) ? 0x11 : 0x22;
                    if (o->pos.x > 0.0f) {
                        off = -off;
                    }
                    i = 0;
                    do {
                        njCalcPointEx(&DAT_8c0e1558[i].p, &tmp);
                        bolt_aim_b(size, flags, &o->arm[i], DAT_8c0e1558[i].ang + o->rot_y + off);
                        i = i + 1;
                    } while (i < 4);
                }
            }
            o->timer = o->timer + 1;
        } else {
            flags = (o->kind & 1) ? 7 : 4;
            i = 0;
            do {
                piece_spawn(flags, o, &o->arm[i], 0.4f, 5.0f);
                i = i + 1;
            } while (i < 4);
            o->length = 0.0f;
            o->sub = o->sub + 1;
            if (stage_pos > 2000.0f) {
                o->climb = 0.0f;
                o->state = 4;
            } else {
                o->timer = 0;
                o->state = 2;
            }
        }
        break;
    case 4:
        if (o->done == 0) {
            if (o->climb < 0.25f) {
                o->climb = o->climb + 0.005f;
            }
            o->rot_z = (Sint32)(-o->climb * 12000.0f);
            if (o->pos.x > 0.0f) {
                o->pos.x = o->pos.x + o->climb;
            } else {
                o->pos.x = o->pos.x - o->climb;
            }
        } else {
            task_end(o);
        }
        break;
    }
}

/* 8C096944: the object's init: its state byte 0, its later update FUN_8c096458, two orbits of its kind (byte +0xB8)
   at the angles of its byte +0xBA (and that angle half a turn on), and its count (+0x7C) 0x60, or 0x120 when byte
   +0x6C is set */
void ring_part_init(void *obj)
{
    Uint8 *o = obj;

    o[0x68] = 0;
    *(void **)(o + 0x1B8) = ring_part_burst;
    orbit_make(o[0xB8], o, (Uint32)o[0xBA] << 8);
    orbit_make(o[0xB8], o, (Uint32)o[0xBA] * 0x100 + 0x8000);
    if (o[0x6C] == 0) {
        *(Sint32 *)(o + 0x7C) = 0x60;
    } else {
        *(Sint32 *)(o + 0x7C) = 0x120;
    }
}

/* 8C096EC8: the update of the object while its ring runs (ring_part_start sets it). States: 0 and 1 move it from its
   start to the ring's place as ring_part_burst does (the turn up by 0x120, its speed down by 3 once past 0x4C00);
   at the place it makes the long beam (lbeam_make_full) and the sound 0x10C and goes to 2; 2 raises its speed to 120
   and plays the sound 0x10A at 60; after 256 it fades that sound out, ends the beam (0x80) and goes to 3; 3 climbs
   (its speed up to 0.25 in y) until its model is done. Each frame it turns by its speed and keeps its sound. */
void ring_part_beam(void *obj)
{
    RingPart *o = obj;
    Float f, h;

    switch (o->state) {
    case 0:
        o->timer = 0;
        o->turn = 0;
        o->state = o->state + 1;
    case 1:
        o->turn = o->turn + 0x120;
        if (o->turn < 0x8001) {
            f = (njCos(o->turn) + 1.0f) * 0.5f;
            h = 1.0f - f;
            o->pos.x = o->ring[0] * f + o->start.x * h;
            o->pos.y = o->ring[1] * f + o->start.y * h;
            o->pos.z = o->ring[2] * f + o->start.z * h;
        } else {
            o->pos.x = o->start.x;
            o->pos.y = o->start.y;
            o->pos.z = o->start.z;
            o->timer = 0;
            o->sub = 0;
            o->state = 2;
            o->beam_stop = 0;
            lbeam_make_full((o->kind & 1) ? 0x11 : 0x22, o, o->arm, &o->rot_y, &o->beam_stop);
            o->port_midi = snd_midi_play(o->arm, 0x10C);
        }
        if (o->turn > 0x4C00) {
            o->speed = o->speed - 3;
        }
        break;
    case 2:
        if (o->speed < 0x78) {
            o->speed = o->speed + 2;
        }
        if (o->timer == 60) {
            o->port_shot = snd_shot_play(o->arm, 0x10A);
        }
        if (o->timer > 0x100) {
            if (o->port_shot != -1) {
                snd_shot_fade(o->port_shot, 0x78);
                o->port_shot = -1;
            }
            o->beam_stop = 0x80;
            o->climb = 0.0f;
            o->state = o->state + 1;
        }
        o->timer = o->timer + 1;
        break;
    case 3:
        if (o->done != 0) {
            task_end(o);
            return;
        }
        if (o->climb < 0.25f) {
            o->climb = o->climb + 0.005f;
        }
        o->pos.y = o->pos.y + o->climb;
        break;
    }
    o->rot_y = o->rot_y + o->speed;
    o->port_midi = snd_midi_playing(o->port_midi, 0x10C);
}

/* 8C097168: the object starts its ring: its state byte 1, its update FUN_8c096EC8, and a ring (orbit_ring_create)
   from the point (25, 0, -60) to the zero point, kept in +0x1BC */
void ring_part_start(void *obj)
{
    Uint8 *o = obj;
    Float pts[16];

    o[0x68] = 1;
    *(void **)(o + 0x1B8) = ring_part_beam;
    memset(pts, 0, 0x40);
    pts[0] = 25.0f;
    pts[1] = 0.0f;
    pts[2] = -60.0f;
    *(void **)(o + 0x1BC) = orbit_ring_create(pts);
}
