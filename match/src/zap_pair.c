/* zap_pair.c: a pair of zaps that run out to either side of a place (zap.h): zap_pair_make builds the spec both
   zaps are made from and makes them, the first of kind 0 and the second of kind 1. */
#include "sdk.h"
#include "zap.h"
#include "zap_pair.h"

/* the spec zap_make reads: 14 floats, then the bytes at 0x39 (kind, mode, the sound flags); 0x38 is not read */
typedef struct ZapSpec {
    Float f[14];
    Uint8 unk_38;
    Uint8 kind;
    Uint8 mode;
    Uint8 snd_a;
    Uint8 snd_b;
    Uint8 snd_c;
} ZapSpec;

/* 8C0B0F00: a pair of zaps from a place: place[1] is its x, place[2] its span (the zaps' speeds come from it). dx is how
   far either side of x the zaps go; the first zap plays snd_a when dx is 0, and both are kind 0 and 1. side 0 starts
   them at x; any other side starts them at -25 and 25, with their lerps' ends at 50 */
void zap_pair_make(Float dx, Float *place, Uint8 side, Uint8 snd_b, Uint8 snd_c)
{
    ZapSpec s;

    s.f[1] = 50.0f;
    s.f[2] = 0.0f;
    s.mode = 1;
    if (side == 0) {
        s.f[6] = 32.5f;
        s.f[8] = 1092.0f;
    } else {
        s.f[6] = 50.0f;
        s.f[8] = 32768.0f / place[2];
    }
    s.f[9] = place[1];
    s.f[10] = 32768.0f / (place[2] * 0.5f);
    s.f[11] = 0.0f;
    s.f[12] = 0.0f;
    s.f[13] = 0.0f;
    s.snd_a = (dx == 0.0f);
    s.kind = 0;
    s.snd_b = snd_b;
    s.snd_c = snd_c;
    if (side == 0) {
        s.f[0] = place[1];
    } else {
        s.f[0] = -25.0f;
    }
    s.f[7] = place[1] - dx;
    zap_make(s.f);

    s.snd_a = 0;
    s.snd_b = 0;
    s.snd_c = 0;
    if (side == 0) {
        s.f[0] = place[1];
    } else {
        s.f[0] = 25.0f;
    }
    s.f[7] = place[1] + dx;
    s.kind = 1;
    zap_make(s.f);
}
