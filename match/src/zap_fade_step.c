/* zap_fade_step.c: a fade part's step (zap_fade_make: a family B part whose extra is a counter, u16 at +0). Its phase
   (unk_68) goes: 0, its speed is the frame's time and its counter goes up, and past 80 frames it goes on; 1, its speed goes
   up by 0.02 a frame until it is positive, then the counter is 0 and it goes on; 2, its counter goes up and past 75 its
   speed goes up by 0.0125 a frame, and it ends (1) when it is out of view. Each frame its y goes on by its speed (except
   when it ends). */
#include "sdk.h"
#include "part.h"
#include "zap_part.h"

#define ZAP_FRAME_TIME (*(Float *)0x8C200DF4)   /* DAT_8c200df4: the frame's time */

/* 8C0B05BC: a fade part's step (work: its PartB, its phase unk_68, its counter at its extra). Returns 1 to end the part */
Sint32 zap_fade_step(void *work)
{
    PartB *w = work;
    Uint16 n;

    switch (w->unk_68) {
    case 0:
        w->p.vel.y = ZAP_FRAME_TIME;
        n = *(Uint16 *)w->extra;
        *(Uint16 *)w->extra = n + 1;
        if (n > 80) {
            w->unk_68 = w->unk_68 + 1;
        }
        break;
    case 1:
        w->p.vel.y = w->p.vel.y + 0.02f;
        if (w->p.vel.y > 0.0f) {
            *(Uint16 *)w->extra = 0;
            w->unk_68 = w->unk_68 + 1;
        }
        break;
    case 2:
        n = *(Uint16 *)w->extra;
        *(Uint16 *)w->extra = n + 1;
        if (n > 75) {
            w->p.vel.y = w->p.vel.y + 0.0125f;
            if (w->p.culled != 0) {
                return 1;
            }
        }
        break;
    }
    w->p.pos.y = w->p.pos.y + w->p.vel.y;
    return 0;
}
