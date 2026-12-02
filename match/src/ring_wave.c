/* ring_wave.c: three rings the objects make (ring_wave.h): each a wave (wave_create, 63 segments) at a place of the
   object's work, with its radii and their change, its sprite, its flags, its alpha and its duration set as each one is. */
#include "sdk.h"
#include "wave_fx.h"
#include "ring_wave.h"

/* 8C0CA42C: a ring at the work's place +0x11C, its radius speed (fr4) spreading (inner 0 growing, outer the speed, both
   changes speed * 4 / 75), sprite 0x18E0000, flags 5, alpha 255, the alpha's step -17 from frame 60 */
void ring_wave_a(Uint8 *work, Float speed)
{
    WaveSpec spec;
    Sint32 rot[3];
    Float scale[2];
    Float factor[2];
    Float change;

    rot[0] = 0;
    rot[1] = 0;
    rot[2] = 0;
    scale[0] = 1.0f;
    scale[1] = 1.0f;
    factor[0] = 1.0f;
    factor[1] = 1.0f;
    change = speed * 4.0f / 75.0f;

    spec.pos = (Float *)(work + 0x11C);
    spec.rot = rot;
    spec.scale = scale;
    spec.factor = factor;
    *(Float *)&spec.r1 = 0.0f;
    *(Float *)&spec.dr1 = change;
    *(Float *)&spec.r2 = speed;
    *(Float *)&spec.dr2 = change;
    *(Float *)&spec.v = 1.0f;
    *(Float *)&spec.dv = 0.0f;
    spec.sprite = 0x018E0000;
    spec.flags = 5;
    spec.step = (Uint16)-17;
    spec.alpha = 0xFF;
    spec.duration = 60;
    wave_create(&spec, 63);
}

/* 8C0CA4F4: a ring at the work's place +0x11C that shrinks (both radii the speed, the inner one's change -speed / 24, the
   outer 0), its factor 1.05, sprite 0x18E0000, flags 7, the alpha from 0 with a step of 10 */
void ring_wave_b(Uint8 *work, Float speed)
{
    WaveSpec spec;
    Sint32 rot[3];
    Float scale[2];
    Float factor[2];

    rot[0] = 0;
    rot[1] = 0;
    rot[2] = 0;
    scale[0] = 1.0f;
    scale[1] = 1.0f;
    factor[0] = 1.05f;
    factor[1] = 1.05f;

    spec.pos = (Float *)(work + 0x11C);
    spec.rot = rot;
    spec.scale = scale;
    spec.factor = factor;
    *(Float *)&spec.r1 = speed;
    *(Float *)&spec.dr1 = -speed / 24.0f;
    *(Float *)&spec.r2 = speed;
    *(Float *)&spec.dr2 = 0.0f;
    *(Float *)&spec.v = 1.0f;
    *(Float *)&spec.dv = 0.0f;
    spec.sprite = 0x018E0000;
    spec.flags = 7;
    spec.step = 10;
    spec.alpha = 0;
    spec.duration = 0;
    wave_create(&spec, 63);
}

/* 8C0CA5B8: a ring at the work's place +0x68 that grows from a radius of 12.5 (its change 0.078125), sprite 0x1850000,
   flags 1, alpha 255, the alpha's step -8 from frame 15 */
void ring_wave_c(Uint8 *work)
{
    WaveSpec spec;
    Sint32 rot[3];
    Float scale[2];
    Float factor[2];

    rot[0] = 0;
    rot[1] = 0;
    rot[2] = 0;
    scale[0] = 1.0f;
    scale[1] = 1.0f;
    factor[0] = 1.0f;
    factor[1] = 1.0f;

    spec.pos = (Float *)(work + 0x68);
    spec.rot = rot;
    spec.scale = scale;
    spec.factor = factor;
    *(Float *)&spec.r1 = 0.0f;
    *(Float *)&spec.dr1 = 0.0f;
    *(Float *)&spec.r2 = 12.5f;
    *(Float *)&spec.dr2 = 0.078125f;
    *(Float *)&spec.v = 1.0f;
    *(Float *)&spec.dv = 0.0f;
    spec.sprite = 0x01850000;
    spec.flags = 1;
    spec.step = (Uint16)-8;
    spec.alpha = 0xFF;
    spec.duration = 15;
    wave_create(&spec, 63);
}
