/* puff.c: the puffs: tasks on list 2 (work 0x2C) that fall from a place by their speed, spinning, and are drawn as
   sprites at the camera's place; the sequence (task on list 2, work 4) makes them over the stage's position, and at
   its end lights the light and plays a sound */
#include "sdk.h"
#include "task.h"
#include "sprite.h"
#include "sound.h"
#include "light.h"
#include "camera.h"
#include "puff.h"

extern Uint32 rand16(void);                            /* 8C079530 */
extern Float rand_f(void);                             /* 8C07954C */
extern Float DAT_8c0e70fc[];                           /* 8C0E70FC: the four x places of the third phase's puffs */

/* 8C09DCD0: a puff's draw: its sprite at its place (from the camera's view, turned by the camera's roll), its colour
   glow from kind */
void dust_puff_draw(void *work)
{
    Puff *p = work;

    njPushMatrixEx();
    njRotateZ(0, -DAT_8c1e7e90->ang[2]);
    njTranslate(0, p->x, p->y, p->z - (Float)DAT_8c1e7e90->dist);
    draw_color_b = (Uint32)p->kind << 24 | 0x00C89164;
    sprite_draw_here_nearer(p->dz, 0x11880000, p->sprite, (NJS_POINT2 *)p->scale, p->angle);
    njPopMatrixEx();
}

/* 8C09DD6C: a puff's update: ends once it is below -100; else it turns by spin and falls by its speed */
void dust_puff_update(void *work)
{
    Puff *p = work;

    if (-100.0f <= p->y) {
        p->angle = p->angle + p->spin;
        p->y = p->y + p->vy;
    } else {
        task_end(p);
    }
}

/* 8C09DDA8: makes a puff (task dust_puff_update, draw dust_puff_draw, work 0x2C, list 2): its place x = p2 * rand + p1 at
   y 100, its fall p5 * rand + p4, its scale p7 * rand + p6, its nearer distance p3 - the fall; its kind byte, its
   sprite, its angle (rand16) and its spin */
void dust_puff_create(Float p1, Float p2, Float p3, Float p4, Float p5, Float p6, Float p7, Uint8 kind, Sint32 spin)
{
    Puff *p;

    p = task_create(dust_puff_update, dust_puff_draw, 0x2C, 2);
    if (p != 0) {
        p->x = p2 * rand_f() + p1;
        p->y = 100.0f;
        p->z = 0.0f;
        p->vy = p5 * rand_f() + p4;
        p->scale[0] = p7 * rand_f() + p6;
        p->scale[1] = p7 * rand_f() + p6;
        p->dz = p3 - p->vy;
        p->sprite = (rand16() & 3) + 0x1020C;
        p->kind = kind;
        p->angle = rand16();
        p->spin = spin;
    }
}

/* 8C09DE9C: the puff sequence's update: state 0 waits for timer 32; state 1 makes a puff every 32 frames until
   timer 1200; state 2 makes one every 16 until 1696, then plays sound 0x100 and sets the light's colour to white;
   state 3 makes one every 16 (its x from a table) until timer 1856, and ends. The timer counts up each frame. */
void puff_seq_update(void *work)
{
    PuffSeq *s = work;

    if (s->state == 0) {
        if (s->timer > 32) {
            s->state = s->state + 1;
        }
    } else if (s->state == 1) {
        if ((s->timer & 31) == 0) {
            dust_puff_create(0.0f, 30.0f, -25.0f, -1.5f, 0.25f, 11.25f, 1.25f, 110, rand16() & 127);
        }
        if (s->timer > 0x4B0) {
            s->state = s->state + 1;
        }
    } else if (s->state == 2) {
        if ((s->timer & 15) == 0) {
            dust_puff_create(0.0f, 30.0f, 25.0f, -2.75f, 0.25f, 11.25f, 1.25f, 70, rand16() & 127);
        }
        if (s->timer > 0x6A0) {
            snd_midi_play(0, 0x100);
            light.r = 1.0f;
            light.g = 1.0f;
            light.b = 1.0f;
            s->state = s->state + 1;
        }
    } else if (s->state == 3) {
        if ((s->timer & 15) == 0) {
            dust_puff_create(DAT_8c0e70fc[(s->timer >> 4) & 3], 0.0f, 25.0f, -3.0f, 0.25f, 11.25f, 0.0f, 70, 0);
        }
        if (s->timer > 0x740) {
            task_end(s);
            return;
        }
    }
    s->timer = s->timer + 1;
}

/* 8C09E028: makes the puff sequence (task puff_seq_update, no draw, work 4, list 2) at state 0, timer 0 */
void puff_seq_start(void)
{
    PuffSeq *s;

    s = task_create(puff_seq_update, 0, 4, 2);
    if (s != 0) {
        s->state = 0;
        s->timer = 0;
    }
}
