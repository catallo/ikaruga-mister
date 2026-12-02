/* wave_make.c: two waves of 31 segments made at a place (wave_make.h): their specs (WaveSpec, wave_fx.h) and the make. */
#include "sdk.h"
#include "wave_fx.h"
#include "wave_make.h"

extern Wave *wave_create(WaveSpec *spec, Uint8 count);     /* 8C08CAA0: a wave from a spec (wave_fx.c) */

/* 8C0CD658: a flash: its place and turn as given, its bank (the low byte of the argument) in the sprite, its scale 0.925 and
   factor 1.05, its radius 20 shrinking by 0.833 a frame, its texture v 1 (0 change), its alpha from 0 rising by 10 a frame
   from the start, 31 segments */
#ifdef __MWERKS__
void wave_flash_make(Uint32 bank, Float *pos, Sint32 *rot)
#else
Wave *wave_flash_make(Uint32 bank, Float *pos, Sint32 *rot)     /* (the host's returns the wave: spread_wave.c says why) */
#endif
{
    WaveSpec spec;
    Float scale[2];
    Float factor[2];

    scale[0] = scale[1] = 0.925f;
    factor[0] = factor[1] = 1.05f;
    spec.pos = pos;
    spec.rot = rot;
    spec.scale = scale;
    spec.factor = factor;
    spec.r1 = 0x41A00000;               /* 20.0 */
    spec.dr1 = 0xBF555555;              /* -0.833 */
    spec.r2 = 0x41A00000;               /* 20.0 */
    spec.dr2 = 0;
    spec.v = 0x3F800000;                /* 1.0 */
    spec.dv = 0;
    spec.sprite = ((bank & 0xFF) << 16) | 0x1800000;
    spec.flags = 3;
    spec.step = 10;
    spec.alpha = 0;
    spec.duration = 0;
#ifdef __MWERKS__
    wave_create(&spec, 31);
#else
    return wave_create(&spec, 31);
#endif
}

/* 8C0CD710: a fade: as the flash, but its radius 20 growing by 0.875 a frame from 0 at 1.125 (its radius change), its
   texture v at 0.5 changing by 0.01, its alpha 255 fading by 8 a frame after 50 frames, 31 segments */
#ifdef __MWERKS__
void wave_fade_make(Uint32 bank, Float *pos, Sint32 *rot)
#else
Wave *wave_fade_make(Uint32 bank, Float *pos, Sint32 *rot)     /* (the host's returns the wave: spread_wave.c says why) */
#endif
{
    WaveSpec spec;
    Float scale[2];
    Float factor[2];

    scale[0] = scale[1] = 0.925f;
    factor[0] = factor[1] = 1.0f;
    spec.pos = pos;
    spec.rot = rot;
    spec.scale = scale;
    spec.factor = factor;
    spec.r1 = 0;                        /* 0.0 */
    spec.dr1 = 0x3F900000;              /* 1.125 */
    spec.r2 = 0x41A00000;               /* 20.0 */
    spec.dr2 = 0x3F600000;              /* 0.875 */
    spec.v = 0x3F000000;                /* 0.5 */
    spec.dv = 0x3C23D70A;               /* 0.01 */
    spec.sprite = ((bank & 0xFF) << 16) | 0x1800000;
    spec.flags = 1;
    spec.step = (Uint16)-8;
    spec.alpha = 255;
    spec.duration = 50;
#ifdef __MWERKS__
    wave_create(&spec, 31);
#else
    return wave_create(&spec, 31);
#endif
}
