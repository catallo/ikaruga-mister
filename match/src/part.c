/* part.c: the parts (part.h): three kinds of a model with a hit object, made on list 3 by part_a_make, part_b_make
   and part_c_make from a 0x3C init struct (part_make of body.c sets the object up). Each draws its model at its
   place and puts the hit object in side 3's hit list (A and B unless told not to), with a small flash sprite in front;
   each update lets the stage bar know of it, ends the part when the caller's routine says so, and when the hit
   points have run out bursts the part (kill_fx) with a sound and ends it; else steps the motion. */
#include "sdk.h"
#include "task.h"
#include "camera.h"
#include "sprite.h"
#include "collide.h"
#include "obj_draw.h"
#include "spray.h"
#include "sound.h"
#include "motion.h"
#include "stage_bar.h"
#include "body.h"
#include "part.h"

extern Uint32 rand16(void);                              /* 8C079530 */
extern Float rand_f(void);                               /* 8C07954C: -1 to 1 */
extern void LAB_8c042cda(NJS_CNK_MODEL *model);          /* 8C042CDA: the second node's draw routine */
extern HitPart DAT_8c0e0894[];                           /* 8C0E0894: A's hit parts */
extern HitPart DAT_8c0e089c[];                           /* 8C0E089C */
extern HitPart DAT_8c0e08a4[];                           /* 8C0E08A4: B's */
extern HitPart DAT_8c0e08ac[];                           /* 8C0E08AC */
extern HitPart DAT_8c0e08c4[];                           /* 8C0E08C4: C's */
extern HitPart DAT_8c0e08dc[];                           /* 8C0E08DC */
extern Uint16 DAT_8c0e0778[8];                           /* 8C0E0778: A's kill sounds */

/* 8C093CAC: family A's draw: unless flags bit 0 is set, its model by nodes at its place (turned a quarter about X, then Y
   and Z); drawn, and flags bit 1 clear: in side 3's hit list; a flash sprite (a random size, the colour by the
   team's bit 0) one in front of it */
void part_a_draw(void *work)
{
    PartA *a = work;
    Uint32 flags;
    NJS_POINT2 sc;

    if ((a->flags & 1) == 0) {
        njPushMatrixEx();
        njTranslate(0, a->p.pos.x, a->p.pos.y, a->p.pos.z - (Float)DAT_8c1e7e90->dist);
        njRotateX(0, 0x4000);
        njRotateY(0, a->p.rot_y);
        njRotateZ(0, a->p.rot_z);
        a->p.culled = obj_model_draw_nodes_motion(a->frame, 0x8000001, 0x10002, (DrawObj *)&a->p.hit, a->nodes, a, 0);
        if (a->p.culled == 0 && (a->flags & 2) == 0) {
            hit_list_add(3, &a->p.hit);
            njTranslate(0, 0.0f, 0.0f, -1.0f);
            if ((a->p.hit.team & 1) == 0) {
                flags = 0x840000;
            } else {
                flags = 0x870000;
            }
            flags = 0x1000102 | flags;
            sc.x = sc.y = rand_f() * 0.01f + 0.0625f;
            sprite_draw_3d(flags, 0x10A02, &sc, 0);
        }
        njPopMatrixEx();
    }
}

/* 8C093E0C: family A's update: its hit object to the stage bar; with no hit points left: burst (kill_fx 0x41, 5)
   and one of eight sounds, ended; else the caller's step routine (not 0 ends the part), else (flags bit 0 clear) its
   motion goes on by 2 */
void part_a_update(void *work)
{
    PartA *a = work;

    stage_bar_set(&a->p.hit);
    if (a->p.hit.hp == 0) {
        kill_fx(0x41, (Uint8 *)&a->p.hit, &a->p.pos, (Uint32)&a->p.vel, 1.5f, 5);
        snd_shot_play(&a->p.pos, DAT_8c0e0778[rand16() & 7]);
        task_end(a);
    } else if (a->step(a) != 0) {
        task_end(a);
    } else if ((a->flags & 1) == 0) {
        motion_step(1, 0x10002, 0, &a->frame, 2.0f);
    }
}

/* 8C093EC8: family A's end: its nodes are closed */
void part_a_end(void *work)
{
    model_nodes_close(((PartA *)work)->nodes);
}

/* 8C093ED4: makes a family A part (list 3, work 0x7C and extra_size) from src: its nodes opened, its second node's draw
   set, its end routine; the hit object (hp 2); returns it, 0 when no task was made */
PartA *part_a_make(Sint32 *src, Sint32 extra_size)
{
    PartA *a = task_create(part_a_update, part_a_draw, extra_size + 0x7C, 3);

    if (a != 0) {
        a->nodes = model_nodes_open(0x10002);
        a->nodes[1].draw = LAB_8c042cda;
        ((Task *)a)[-1].end = part_a_end;
        a->unk_68 = 0;
        a->frame = 0.0f;
        a->flags = 0;
        a->unk_6a = 0;
        part_make((Uint8 *)a, src, 2, (Sint32)DAT_8c0e0894, (Sint32)DAT_8c0e089c);
        a->p.hit.kind |= 0x20;
        a->extra = (Uint8 *)a + 0x7C;
    }
    return a;
}

/* 8C093F84: family B's draw: its model with its motion at its place (turned 0x3800 about X, then Y and Z); drawn: in
   side 3's hit list unless flags bit 1, a flash sprite two behind it */
void part_b_draw(void *work)
{
    PartB *b = work;
    Uint32 flags;
    NJS_POINT2 sc;

    njPushMatrixEx();
    njTranslate(0, b->p.pos.x, b->p.pos.y, b->p.pos.z - (Float)DAT_8c1e7e90->dist);
    njRotateX(0, 0x3800);
    njRotateY(0, b->p.rot_y);
    njRotateZ(0, b->p.rot_z);
    b->p.culled = obj_model_draw_motion(b->frame, 0x8000001, 0x10003, (DrawObj *)&b->p.hit, 0);
    if (b->p.culled == 0) {
        if ((b->flags & 2) == 0) {
            hit_list_add(3, &b->p.hit);
        }
        njTranslate(0, 0.0f, -2.0f, 0.0f);
        if ((b->p.hit.team & 1) == 0) {
            flags = 0x840000;
        } else {
            flags = 0x870000;
        }
        flags = 0x1000102 | flags;
        sc.x = sc.y = rand_f() * 0.01f + 0.1f;
        sprite_draw_3d(flags, 0x10A02, &sc, 0);
    }
    njPopMatrixEx();
}

/* 8C0940C8: family B's update: its hit object to the stage bar; with no hit points left: its dying routine if any,
   the burst (kill_fx, 0x42 with flags bit 2, else 0xC2; 5), a sound (9 with flags bit 3, else 8), ended; else the
   caller's step routine (not 0 ends the part), else its motion goes on by 1 */
void part_b_update(void *work)
{
    PartB *b = work;
    Uint32 kind;

    stage_bar_set(&b->p.hit);
    if (b->p.hit.hp == 0) {
        if (b->dying != 0) {
            b->dying(b);
        }
        kind = 0x42;
        if ((b->flags & 4) == 0) {
            kind = kind | 0x80;
        }
        kill_fx(kind, (Uint8 *)&b->p.hit, &b->p.pos, (Uint32)&b->p.vel, 1.75f, 5);
        if ((b->flags & 8) == 0) {
            snd_shot_play(&b->p.pos, 8);
        } else {
            snd_shot_play(&b->p.pos, 9);
        }
        task_end(b);
    } else if (b->step(b) != 0) {
        task_end(b);
    } else {
        motion_step(1, 0x10003, 0, &b->frame, 1.0f);
    }
}

/* 8C09419C: makes a family B part (list 3, work 0x7C and extra_size) from src; the hit object (hp 2); returns it, 0
   when no task was made */
PartB *part_b_make(Sint32 *src, Sint32 extra_size)
{
    PartB *b = task_create(part_b_update, part_b_draw, extra_size + 0x7C, 3);

    if (b != 0) {
        b->unk_68 = 0;
        b->frame = 0.0f;
        b->flags = 0;
        part_make((Uint8 *)b, src, 2, (Sint32)DAT_8c0e08a4, (Sint32)DAT_8c0e08ac);
        b->p.hit.kind |= 0x20;
        b->dying = 0;
        b->extra = (Uint8 *)b + 0x7C;
    }
    return b;
}

/* 8C09421C: family C's draw: its model with its motion at its place (a quarter about X, then Y, X again and Z);
   drawn: in side 3's hit list, a flash sprite in front and below it */
void part_c_draw(void *work)
{
    PartC *c = work;
    Uint32 flags;
    NJS_POINT2 sc;

    njPushMatrixEx();
    njTranslate(0, c->p.pos.x, c->p.pos.y, c->p.pos.z - (Float)DAT_8c1e7e90->dist);
    njRotateX(0, 0x4000);
    njRotateY(0, c->p.rot_y);
    njRotateX(0, c->p.rot_x);
    njRotateZ(0, c->p.rot_z);
    c->p.culled = obj_model_draw_motion(c->frame, 0x8000001, 0x10004, (DrawObj *)&c->p.hit, 0);
    if (c->p.culled == 0) {
        hit_list_add(3, &c->p.hit);
        njTranslate(0, 0.0f, -0.5f, 1.25f);
        if ((c->p.hit.team & 1) == 0) {
            flags = 0x840000;
        } else {
            flags = 0x870000;
        }
        flags = 0x1000102 | flags;
        sc.x = sc.y = rand_f() * 0.01f + 0.0625f;
        sprite_draw_3d(flags, 0x10A02, &sc, 0);
    }
    njPopMatrixEx();
}

/* 8C094360: family C's update: its hit object to the stage bar; with no hit points left: the burst (kill_fx, 0x42
   with flags bit 2, else 0xC2; 5), sound 11, ended; else the caller's step routine (not 0 ends the part), else its
   motion (number, flags) goes on by 1 */
void part_c_update(void *work)
{
    PartC *c = work;
    Uint32 kind;

    stage_bar_set(&c->p.hit);
    if (c->p.hit.hp == 0) {
        kind = 0x42;
        if ((c->flags & 4) == 0) {
            kind = kind | 0x80;
        }
        kill_fx(kind, (Uint8 *)&c->p.hit, &c->p.pos, (Uint32)&c->p.vel, 1.75f, 5);
        snd_shot_play(&c->p.pos, 11);
        task_end(c);
    } else if (c->step(c) != 0) {
        task_end(c);
    } else {
        motion_step(c->motion_flags, 0x10004, c->motion, &c->frame, 1.0f);
    }
}

/* 8C094414: makes a family C part (list 3, work 0x78 and extra_size) from src; the hit object (hp 2); returns it, 0
   when no task was made */
PartC *part_c_make(Sint32 *src, Sint32 extra_size)
{
    PartC *c = task_create(part_c_update, part_c_draw, extra_size + 0x78, 3);

    if (c != 0) {
        c->unk_68 = 0;
        c->frame = 0.0f;
        c->motion_flags = 1;
        c->motion = 0;
        c->flags = 0;
        part_make((Uint8 *)c, src, 2, (Sint32)DAT_8c0e08c4, (Sint32)DAT_8c0e08dc);
        c->p.hit.kind |= 0x20;
        c->extra = (Uint8 *)c + 0x78;
    }
    return c;
}
