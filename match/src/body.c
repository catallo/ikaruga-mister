/* body.c: the beam makers (lbeam_make and its two wrappers: the LBeam task of 0x138 bytes, list 4, update 8C0935E4
   and draw 8C092E5C) and an enemy's parts (part_init sets one up from 6 numbers, made or set as a hit object by
   obj_make / obj_init; part_make and part_setup are its two ways; part_move steps a part by its speed). */
#include "sdk.h"
#include "task.h"
#include "body.h"
#include "lbeam.h"

extern void FUN_8c08a3e8(void *work, void *o, Uint32 team, Uint32 hp, Sint32 power, Uint32 parts1, Uint32 parts2);  /* obj_make */
extern void FUN_8c08a394(void *o, Uint32 team, Uint32 hp, Sint32 power, Uint32 parts1, Uint32 parts2);  /* obj_init */

/* 8C0939E4: makes a beam (LBeam, a task of 0x138 bytes on list 4; update 8C0935E4 and draw 8C092E5C) at scale: its
   side, the byte a at +0x0B, player -1, the numbers f (+0x18), c (+0x24), d (+0x28, its pos pointer) and e (+0x2C, its
   angle pointer), the byte g at +3; the scale and its negative where the update and draw read, 1.0 in others; the
   rest 0. Nothing made when the task is not. */
void lbeam_make(Float scale, Uint8 a, Uint8 side, Sint32 c, Sint32 d, Sint32 e, Sint32 f, Uint8 g)
{
    LBeam *w = task_create(lbeam_update, lbeam_draw, 0x138, 4);

    if (w != 0) {
        w->side = side;
        w->phase = 0;
        w->grow_age = g;
        w->probe = 0;
        w->alpha = 0;
        w->spin_stop = 0;
        w->anim = 0;
        w->mode = 0;
        w->drawn = 0;
        w->fade = 0;
        w->player = -1;
        w->flags = a;
        w->age = 0;
        w->width = 0.0f;
        w->owner_state = (Uint8 *)f;
        w->length = 0.0f;
        w->v_off = 0.0f;
        w->owner = (void *)c;
        w->pos = (Float *)d;
        w->angle = (Angle *)e;
        w->glow = 0.0f;
        w->scale = scale;
        w->quad[0][0].x = -scale;
        w->quad[0][0].y = 0.0f;
        w->quad[0][0].z = 0.0f;
        w->quad[0][1].x = -scale;
        w->quad[0][1].y = 1.0f;
        w->quad[0][1].z = 0.0f;
        w->quad[0][2].x = 0.0f;
        w->quad[0][2].y = 0.0f;
        w->quad[0][2].z = 0.0f;
        w->quad[0][3].x = 0.0f;
        w->quad[0][3].y = 1.0f;
        w->quad[0][3].z = 0.0f;
        w->quad[1][0].x = scale;
        w->quad[1][0].y = 0.0f;
        w->quad[1][0].z = 0.0f;
        w->quad[1][1].x = scale;
        w->quad[1][1].y = 1.0f;
        w->quad[1][1].z = 0.0f;
        w->quad[1][2].x = 0.0f;
        w->quad[1][2].y = 0.0f;
        w->quad[1][2].z = 0.0f;
        w->quad[1][3].x = 0.0f;
        w->quad[1][3].y = 1.0f;
        w->quad[1][3].z = 0.0f;
    }
}

/* 8C093B60: a beam at scale 1.0 (its byte 0 and last byte 0x3C) */
void lbeam_make_full(Sint32 p1, Sint32 p2, Sint32 p3, Sint32 p4, Sint32 p5)
{
    lbeam_make(1.0f, 0, p1, p2, p3, p4, p5, 0x3C);
}

/* 8C093B88: a beam at scale 0.5 */
void lbeam_make_half(Sint32 p1, Sint32 p2, Sint32 p3, Sint32 p4, Sint32 p5)
{
    lbeam_make(0.5f, 0, p1, p2, p3, p4, p5, 0x3C);
}

/* 8C093BB4: a part set up from src: its work's first byte 0, its place and the numbers from src; make 0 makes its
   object (obj_make: team the sprite, hp p4, power 1, parts p5 and p6), make 1 sets an object already made (obj_init:
   the same but without the hit record) */
void part_init(Uint8 make, Uint8 *work, Sint32 *src, Uint32 p4, Sint32 p5, Sint32 p6)
{
    Uint32 team;

    *work = 0;
    *(Sint32 *)(work + 4) = src[0];
    *(Sint32 *)(work + 8) = src[1];
    *(Sint32 *)(work + 0xC) = src[2];
    *(Sint32 *)(work + 0x1C) = src[3];
    *(Sint32 *)(work + 0x20) = src[4];
    *(Sint32 *)(work + 0x24) = src[5];
    if (*(Uint8 *)&src[0xE] == 0) {
        team = 0x35;
    } else {
        team = 0x36;
    }
    if (make == 0) {
        FUN_8c08a3e8(work, work + 0x28, team, p4, 1, p5, p6);
    } else {
        FUN_8c08a394(work + 0x28, team, p4, 1, p5, p6);
    }
}

/* 8C093C3C: part_init with make 0 (obj_make) */
void part_make(Uint8 *work, Sint32 *src, Uint32 p3, Sint32 p4, Sint32 p5)
{
    part_init(0, work, src, p3, p4, p5);
}

/* 8C093C5C: part_init with make 1 (obj_init: the object already set up) */
void part_setup(Uint8 *work, Sint32 *src, Uint32 p3, Sint32 p4, Sint32 p5)
{
    part_init(1, work, src, p3, p4, p5);
}

/* 8C093C7C: a part moves by its speed: its place (x, y, z) up by the speeds (+0x10, +0x14, +0x18) */
void part_move(Float *w)
{
    w[1] = w[1] + w[4];
    w[2] = w[2] + w[5];
    w[3] = w[3] + w[6];
}
