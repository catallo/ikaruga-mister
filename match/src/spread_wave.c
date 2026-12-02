/* spread_wave.c: the two rings a spread makes (wave_create, 31 segments): a ring at its place and angles, with the
   colour's sprite; each is set from the colour byte, the place and the angles the caller gives */
#include "sdk.h"
#include "wave_fx.h"
#include "spread_wave.h"

/* 8C0C0B34: a ring that starts clear and closes in: alpha 0 rising by 10 a frame (its flags 3: the place is translated and
   the v on the other corner), inner radius 20 shrinking by 0.8333333 a frame, outer radius 20 fixed, its factors 1.05 */
#ifdef __MWERKS__
void spread_wave_close(Uint32 colour, Float *pos, Sint32 *rot)
#else
/* the host: the ring is returned. A caller keeps it (ship_pull.c's pull_event, which ends it 24 frames on): the game's
   code leaves wave_create's answer in r0 as it returns, and a host compiler's void function need not (the MiSTer's
   profile-recording build did not: the pair of ships' wave in stage 4 ended a task at address 0) */
Wave *spread_wave_close(Uint32 colour, Float *pos, Sint32 *rot)
#endif
{
    WaveSpec spec;
    Float scale[2], factor[2];

    scale[0] = 1.0f;
    scale[1] = 1.0f;
    factor[0] = 1.05f;
    factor[1] = 1.05f;
    spec.pos = pos;
    spec.rot = rot;
    spec.scale = scale;
    spec.factor = factor;
    *(Float *)&spec.r1 = 20.0f;
    *(Float *)&spec.dr1 = -0.8333333f;
    *(Float *)&spec.r2 = 20.0f;
    *(Float *)&spec.dr2 = 0.0f;
    *(Float *)&spec.v = 1.0f;
    *(Float *)&spec.dv = 0.0f;
    spec.sprite = (colour & 0xFF) << 16 | 0x1800000;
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

/* 8C0C0BE4: a ring that grows and fades: inner radius 0 growing by 1.125 a frame, outer radius 20 growing by 0.875,
   alpha 255 falling by 8 a frame after 50 frames; its flags 1 (the place is followed through a pointer), factors 1.0 */
void spread_wave_burst(Uint32 colour, Float *pos, Sint32 *rot)
{
    WaveSpec spec;
    Float scale[2], factor[2];

    scale[0] = 1.0f;
    scale[1] = 1.0f;
    factor[0] = 1.0f;
    factor[1] = 1.0f;
    spec.pos = pos;
    spec.rot = rot;
    spec.scale = scale;
    spec.factor = factor;
    *(Float *)&spec.r1 = 0.0f;
    *(Float *)&spec.dr1 = 1.125f;
    *(Float *)&spec.r2 = 20.0f;
    *(Float *)&spec.dr2 = 0.875f;
    *(Float *)&spec.v = 0.5f;
    *(Float *)&spec.dv = 0.01f;
    spec.sprite = (colour & 0xFF) << 16 | 0x1800000;
    spec.flags = 1;
    spec.step = -8;
    spec.alpha = 0xFF;
    spec.duration = 50;
    wave_create(&spec, 31);
}
