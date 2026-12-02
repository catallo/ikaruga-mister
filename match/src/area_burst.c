/* area_burst.c: a part's step when its place is in an area (area_probe): in an area it sinks its z by 2.5, bursts
   (kill_burst at its place and velocity, kind 0xC2, speed 1.75) and a shot sound (0x102) plays at its place. */
#include "sdk.h"
#include "part.h"
#include "area.h"
#include "kill_burst.h"
#include "sound.h"
#include "area_burst.h"

/* 8C0AC750: a part's step: when its place (pos) is in an area, it sinks its z by 2.5, bursts and plays the sound, and
   returns 1; otherwise it returns 0 and does nothing */
Sint32 area_burst_step(void *work)
{
    Part *p = work;

    if (area_probe((Float *)&p->pos) != 0) {
        p->pos.z = p->pos.z + 2.5f;
        kill_burst(1.75f, 0xC2, &p->pos, &p->vel, 0x3FFF);
        snd_shot_play(&p->pos, 0x102);
        return 1;
    }
    return 0;
}
