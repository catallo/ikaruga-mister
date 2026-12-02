/* hold_fx.c: the holding task's effects at a side (hold_fx.h): its two spins at its glows, and its burst wave. */
#include "sdk.h"
#include "player_update.h"
#include "spin_fx.h"
#include "wave_fx.h"
#include "hold_draw.h"
#include "hold_fx.h"

extern Uint32 rand16(void);                             /* 8C079530 */

/* 8C0CF5CC: side k's two spins, one in each glow's matrix (+0x178 and +0x1B8 by side): flags 4, or 6 when the ship's
   side byte is set; offset from the work's +0x15C and decay from +0x160, scale 0.03; the owner is the work, its stop
   byte +3; two random numbers turn them */
void hold_spin_make(HoldWork *w, Uint32 k)
{
    Sint32 flags;
    Uint32 r1, r2;
    Uint8 *m;

    flags = 4;
    r1 = rand16();
    r2 = rand16();
    k &= 0xFF;
    if (ships_q[k]->side != 0) {
        flags = 6;
    }
    m = (Uint8 *)w + k * 0x80;
    spin_create(flags, HOLD_F(w, 0x15C), HOLD_F(w, 0x160), 0.03f, w, (Uint8 *)w + 3,
                m + 0x178, (Sint32)r1, (Sint32)r2);
    spin_create(flags, HOLD_F(w, 0x15C), HOLD_F(w, 0x160), 0.03f, w, (Uint8 *)w + 3,
                m + 0x1B8, (Sint32)r1, (Sint32)r2);
}

/* 8C0CF6A0: side k's burst wave: a wave of 31 segments at its place (work +0x278 by side), its scale 2 by 2, its
   factors 1, its inner radius 0 growing by 0.603 a frame, its outer 8 growing by 0.6, its texture's v 1 (not moving),
   alpha 0xFF stepping by -3 from the start; its sprite 0x1800000 with 7 (4 when the ship's side is set) in the colour
   bits */
void hold_burst_wave(HoldWork *w, Uint32 k)
{
    WaveSpec spec;
    Float scale[2];
    Float factor[2];
    Sint32 rot[3];

    k &= 0xFF;
    scale[0] = 2.0f;
    scale[1] = 2.0f;
    factor[0] = 1.0f;
    factor[1] = 1.0f;
    rot[0] = 0;
    rot[1] = 0;
    rot[2] = 0;
    spec.pos = (Float *)((Uint8 *)w + 0x278 + k * 12);
    spec.rot = rot;
    spec.scale = scale;
    spec.factor = factor;
    *(Float *)&spec.r1 = 0.0f;
    *(Float *)&spec.dr1 = 0.603f;
    *(Float *)&spec.r2 = 8.0f;
    *(Float *)&spec.dr2 = 0.6f;
    *(Float *)&spec.v = 1.0f;
    *(Float *)&spec.dv = 0.0f;
    spec.sprite = ((ships_q[k]->side != 0) ? 4 : 7) << 16 | 0x1800000;
    spec.flags = 5;
    spec.step = 0xFFFD;
    spec.alpha = 0xFF;
    spec.duration = 0;
    wave_create(&spec, 31);
}
