/* explode_fx.c: an explosion at a place: a kill burst (kill_burst, speed 1.75, flags 0x41, at the place flying
   down at the fixed speed of the table 8C0E70D8), 20 sparks from it (sparks_burst_q), and the blast sound (6) */
#include "sdk.h"
#include "sound.h"
#include "kill_burst.h"
#include "explode_fx.h"

extern void sparks_burst_q(Sint32 kind, NJS_POINT3 *pos, Sint32 base, Uint32 mask, Float s0, Float s1, Float s2,
                           Float s3, Sint32 n);  /* 8C08C168 */
extern NJS_POINT3 DAT_8c0e70d8;                       /* 8C0E70D8: the burst's velocity (copied to the stack) */

/* 8C09C814: the explosion at the place at +4 of the work given (a wreck's or a shot's place) */
void explode_at(void *work)
{
    NJS_POINT3 *pos = (NJS_POINT3 *)((Uint8 *)work + 4);
    NJS_POINT3 vel;

    vel = DAT_8c0e70d8;
    kill_burst(1.75f, 0x41, pos, &vel, 0xFFFF);
    sparks_burst_q(4, pos, 0, 0xFFFF, 1.2f, 0.75f, 0.175f, 0.025f, 20);
    snd_shot_play(pos, 6);
}
