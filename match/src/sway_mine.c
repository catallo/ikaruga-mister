/* sway_mine.c: a swaying mine (family B part, part_b_make). Made from a spec, it waits its timer, then speeds its fall (its
   speed y gains its rate each frame) while its angle turns to 0x8000; from then it sways in x about its base place by its
   amplitude and a cosine of the angle. When the ship is in an area over it, it bursts and ends; it also ends once culled. */
#include "sdk.h"
#include "part.h"
#include "sway_mine.h"
#include "area.h"
#include "kill_burst.h"
#include "sound.h"

/* 8C0BFEEC: a swaying mine's step. State 0 counts its timer down; then state 1 (its speed y gains the rate and its angle 0x200
   a frame, to 0x8000, then state 2). State 2: when area_probe finds the ship over it, its speed y is reversed, a burst (speed
   1.75, flags 0xC2, mask 0x3FFF) and the sound 0x10B play at its place, and it ends (returns 1); else it ends when culled.
   Every frame it sways: its speed x takes its place x, then its place x is the amplitude times a cosine of the angle plus the
   base x, and its speed x becomes the new place minus the old. Its place y moves by its speed y */
Sint32 sway_mine_step(void *work)
{
    PartB *s = work;
    SwayMineExtra *e = s->extra;

    if (s->unk_68 == 0) {
        e->timer = e->timer - 1;
        if (e->timer == 0) {
            s->unk_68 = s->unk_68 + 1;
        }
    } else if (s->unk_68 == 1) {
        s->p.vel.y = s->p.vel.y + e->rate;
        e->angle = e->angle + 0x200;
        if (e->angle > 0x7FFF) {
            e->angle = 0x8000;
            s->unk_68 = s->unk_68 + 1;
        }
    } else if (s->unk_68 == 2) {
        if (area_probe((Float *)&s->p.pos) != 0) {
            s->p.vel.y = -s->p.vel.y;
            kill_burst(1.75f, 0xC2, &s->p.pos, &s->p.vel, 0x3FFF);
            snd_shot_play(&s->p.pos, 0x10B);
            return 1;
        }
        if (s->p.culled != 0) {
            return 1;
        }
    }
    s->p.vel.x = s->p.vel.x + s->p.pos.x;
    s->p.pos.x = e->amp * njCos(e->angle) + e->base_x;
    s->p.vel.x = s->p.pos.x - s->p.vel.x;
    s->p.pos.y = s->p.pos.y + s->p.vel.y;
    return 0;
}

/* 8C0C0014: makes a swaying mine (part_b_make, room 0x14) from the spec: its extra (base x = the part's x, amp = spec +0x18,
   rate = -2 times the spec's speed y (+0x1C) over 64, timer = spec byte +0x39, angle 0); its place x is base x plus amp,
   its speed x 0, speed y the spec's, speed z 0; its step sway_mine_step. Returns the mine or 0 */
PartB *sway_mine_make(Uint8 *spec)
{
    PartB *s;
    SwayMineExtra *e;

    s = part_b_make((Sint32 *)spec, 0x14);
    if (s != 0) {
        s->step = sway_mine_step;
        e = s->extra;
        e->base_x = s->p.pos.x;
        e->amp = *(Float *)(spec + 0x18);
        s->p.pos.x = e->base_x + e->amp;
        s->p.vel.x = 0.0f;
        s->p.vel.y = *(Float *)(spec + 0x1C);
        s->p.vel.z = 0.0f;
        e->rate = (-s->p.vel.y * 2.0f) / 64.0f;
        e->timer = spec[0x39];
        e->angle = 0;
    }
    return s;
}
