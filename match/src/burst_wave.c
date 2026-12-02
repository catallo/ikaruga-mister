/* burst_wave.c: a burst of wave, bullets and sparks at a place (wave_burst_make), a task that turns a ring of eight
   bolts out from its place over its frames (bolt_ring_update), and four shape matrix thunks (8C0C525C to 8C0C52A6):
   each saves the matrix at the shape's +0x504, +0x544, +0x584 or +0x5C4, as shape_matrix_save does at +0x4C4. */
#include "sdk.h"
#include "ikmath.h"
#include "bullet.h"
#include "wave_fx.h"
#include "bolt.h"
#include "aim.h"
#include "sound.h"

extern Uint32 rand16(void);                             /* 8C079530 */
extern Float rand_f(void);                              /* 8C07954C */
extern void sparks_burst_q(Sint32 kind, NJS_POINT3 *pos, Sint32 base, Uint32 mask, Float s0, Float s1, Float s2, Float s3,
                           Sint32 n);                   /* 8C08C168 */

/* 8C0C525C, 8C0C5270, 8C0C5284, 8C0C5298: a shape's matrix saved at +0x504, +0x544, +0x584, +0x5C4 (njGetMatrix,
   tail-jumped) */
void shape_matrix_504(Uint8 *shape)
{
    njGetMatrix((NJS_MATRIX *)(shape + 0x504));
}

void shape_matrix_544(Uint8 *shape)
{
    njGetMatrix((NJS_MATRIX *)(shape + 0x544));
}

void shape_matrix_584(Uint8 *shape)
{
    njGetMatrix((NJS_MATRIX *)(shape + 0x584));
}

void shape_matrix_5c4(Uint8 *shape)
{
    njGetMatrix((NJS_MATRIX *)(shape + 0x5C4));
}
/* the bolt ring's work (after its task header): its states 0 (set up), 1 (the place moves from one end to the other),
   2 (the ring turns and its bolts are made) */
typedef struct BoltRing {
    Uint32 unk_00;
    Uint8 state;                    /* +0x04: 0 to 2; 3 and more do nothing */
    Uint8 side;                     /* +0x05: 1 for the other side: the places and turns are negated */
    Uint8 snd;                      /* +0x06: the sound's number from snd_midi_play (side 0 only) */
    Uint8 unk_07;
    Uint16 frame;                   /* +0x08: frames run (state 2 makes the ring every fourth) */
    Uint16 unk_0A;
    Sint32 phase;                   /* +0x0C: the angle the place moves on (state 1), 0x80 a frame; then in state 2 */
    Sint32 speed;                   /* +0x10: the ring's radius on the way to its end (state 2) */
    Uint32 unk_14[2];
    Float cur[3];                   /* +0x1C: the place the ring is about */
    Sint32 unk_28;
    Sint32 angle;                   /* +0x2C: the ring's first angle, from the place's angle */
    Sint32 unk_30;
    Float off[2];                   /* +0x34: what is added to each bolt's place (x, y) */
    Uint32 unk_3C;
    Float from[3];                  /* +0x40: where the place starts */
    Float to[3];                    /* +0x4C: where the place ends */
    Sint32 aim;                     /* +0x58: the aim angle at the place (aim_angle, 2) */
} BoltRing;

/* 8C0C5930: a burst at the place (x and y from the caller's work at +0x14, +0x18, or y 20 when flag is 0; z 20): a
   wave of 31 segments, a bullet, a ring of ten bullets, four sets of eight sparks in random directions and forty
   sparks all round */
void wave_burst_make(Uint8 *p, Uint8 flag)
{
    NJS_POINT3 pos, vel;
    Uint32 angle, spin;
    Sint32 base;
    Sint32 i;
    Float s;

    pos.x = *(Float *)(p + 0x14);
    pos.y = flag ? *(Float *)(p + 0x18) : 20.0f;
    pos.z = 20.0f;
    vel.x = 0.0f;
    vel.y = 0.0f;
    vel.z = 0.0f;
    wave_spawn(4, (Float *)&pos, 0, 31, 2.0f, 1.0f, 8.0f);
    angle = rand16();
    spin = (rand16() & 0x1FF) - 0x100;
    bullet_create(0, &pos, &vel, angle, spin, 0.0f, 0.95f, 6.0f);
    bullet_ring(2, &pos, &vel, 10, 3.5f, 1.0f, 0.75f, 3.25f, 0.95f);
    for (i = 0; i < 4; i++) {
        s = rand_f() * 0.75f + 2.5f;
        base = (rand16() & 0x3FFF) + 0x6000;
        sparks_burst_q(4, &pos, base, 0, s, 0.4f, 0.25f, 0.125f, 8);
    }
    sparks_burst_q(4, &pos, 0x8000, 0xFFFF, 4.0f, 0.75f, 0.25f, 0.125f, 40);
}

/* 8C0C5B60: a task's update of a bolt ring: state 0 sets its place's start and end (by side) and the sound's place;
   state 1 moves the place from its start to its end over 0x80 steps of the phase, aiming at the ship when it is there
   and playing the sound (side 0) once it is; state 2 turns the ring of bolts (eight bolts at 2.0 on the ring, every
   fourth frame) and moves its radius to 0 then ring's own speed. Returns 0. */
Sint32 bolt_ring_update(void *work)
{
    BoltRing *b = work;
    NJS_POINT3 pd;
    Float s, t, f;
    Sint32 target, r13, a;
    Uint16 frame;
    Uint8 k;

    if (b->state == 0) {
        b->from[0] = b->side ? 25.0f : -25.0f;
        b->from[1] = 15.0f;
        b->from[2] = 20.0f;
        b->to[0] = b->side ? 25.0f : -25.0f;
        b->to[1] = 17.5f;
        b->to[2] = 0.0f;
        b->unk_28 = 0;
        b->angle = b->side ? (Sint32)0xFFFF6C00 : 0x9400;
        b->unk_30 = 0;
        b->speed = 0x1400;
        b->phase = 0;
        b->state++;
    } else if (b->state == 1) {
        b->phase += 0x80;
        if (b->phase < 0x4000) {
            s = njSin(b->phase);
            t = 1.0f - s;
            b->cur[0] = s * b->to[0] + b->from[0] * t;
            b->cur[1] = s * b->to[1] + b->from[1] * t;
            b->cur[2] = s * b->to[2] + b->from[2] * t;
            b->angle = aim_angle(2, b->cur);
            b->aim = b->angle;
        } else {
            if (b->side == 0) {
                b->snd = (Uint8)snd_midi_play(0, 0x102);
            }
            b->cur[0] = b->to[0];
            b->cur[1] = b->to[1];
            b->cur[2] = b->to[2];
            b->phase = 0;
            b->frame = 0;
            b->state++;
        }
    } else if (b->state == 2) {
        if (b->speed < 0xA01) {
            b->phase += 0x30;
            s = njSin(b->phase);
            b->angle = (Sint32)(s * 3072.0f + 37888.0f);
            if (b->side) {
                b->angle = -b->angle;
            }
        } else {
            f = (Float)(b->speed - 0xA00) / 2560.0f;
            target = b->side ? 0x6C00 : (Sint32)0xFFFF9400;
            b->angle = (Sint32)((1.0f - f) * (Float)target + (Float)b->aim * f);
            b->speed -= 16;
        }
        frame = b->frame;
        b->frame = frame + 1;
        if ((frame & 3) == 0) {
            r13 = b->speed;
            a = b->angle - (r13 * 3 + (r13 >> 1));
            for (k = 0; k < 8; k++) {
                polar_point(2.0f, a, &pd);
                pd.x = pd.x + b->off[0];
                pd.y = pd.y + b->off[1];
                pd.z = 1.0002f;
                bolt_aim_a(1.75f, (k & 1) ? 0x22 : 0x11, &pd, a);
                a += r13;
            }
        }
    }
    return 0;
}

