/* pair_fx.c: the pair of big objects: a controller task on list 3 (one byte of work) that ends the pair when the
   stage passes 2100 (and, before that, when its byte is 0, after FUN_8c09915c); the two objects' models */
#include "sdk.h"
#include "task.h"
#include "model.h"
#include "script.h"
#include "sprite.h"
#include "obj_draw.h"
#include "collide.h"
#include "pair_fx.h"

extern void FUN_8c09915c(void);                        /* 8C09915C (not named) */
extern Uint8 *FUN_8c09744c(Uint32 *spec);              /* 8C09744C: makes a big object from a spec of 0x40 bytes */
extern Uint32 DAT_8c0e14d8[32];                        /* 8C0E14D8: the two objects' specs */
extern StageCam *DAT_8c1e7e90;                       /* 8C1E7E90: the camera (script.h) */
extern void node_flash(Uint32 kind);                   /* 8C095E8C (node_fx.c) */

/* 8C096188: the controller's update: past stage position 2100 it ends; else, when its byte is 0, it ends too, after
   FUN_8c09915c */
void pair_update(void *work)
{
    if (stage_state_q.pos > 2100.0f) {
        task_end(work);
    } else if (((Uint8 *)work)[0] == 0) {
        FUN_8c09915c();
        task_end(work);
    }
}

/* 8C0961D0: makes the controller (pair_update, no draw, one byte of work, list 3, its byte 4) and two big objects
   from the two halves of the spec table: each object's +0x1C0 is the controller */
void pair_create(void)
{
    Uint32 spec[32];
    Uint8 *work;
    Uint8 *obj;
    Sint32 i;

    for (i = 0; i < 32; i++) {
        spec[i] = DAT_8c0e14d8[i];
    }
    work = task_create(pair_update, 0, 1, 3);
    if (work != 0) {
        *work = 4;
        obj = FUN_8c09744c(spec);
        *(void **)(obj + 0x1C0) = work;
        obj = FUN_8c09744c(spec + 16);
        *(void **)(obj + 0x1C0) = work;
    }
}

/* 8C09623C: a big object's first model's draw: model 0x30003, with bit 0x10000 when its byte +0xB8 is set, and
   bit 0 (the flag of this draw) */
Sint32 pair_model_a(void *obj)
{
    Uint32 flags;

    if (((Uint8 *)obj)[0xB8] != 0) {
        flags = 0x10000;
    } else {
        flags = 0;
    }
    return model_draw(flags | 1, 0x30003);
}

/* 8C09626C: the second big object's model: as pair_model_a, the model 0x30004 */
Sint32 pair_model_b(void *obj)
{
    Uint32 flags;

    if (((Uint8 *)obj)[0xB8] != 0) {
        flags = 0x10000;
    } else {
        flags = 0;
    }
    return model_draw(flags | 1, 0x30004);
}

/* 8C09629C: a big object's draw: its model at its place (the camera's distance off its z), turned by its two
   angles; while its model's result is 0 it has its flash and its hit place; then, while its length is over 0, four
   beam sprites at its four places, each turned a quarter turn further than the last */
void pair_draw(void *work)
{
    PairObj *p = work;
    Uint32 flags;
    Float dist;
    Float sc[2];
    Sint32 angle;
    Sint32 i;

    dist = (Float)DAT_8c1e7e90->dist;
    njPushMatrixEx();
    njTranslate(0, p->pos.x, p->pos.y, p->pos.z - dist);
    njRotateX(0, 0x4000);
    njRotateY(0, p->rot_y);
    njRotateZ(0, p->rot_z);
    p->done = obj_model_draw_nodes_motion(p->frame, 0x8000001, 0x30002, (DrawObj *)&p->unk_28, p->nodes, p, 2);
    if (p->done == 0) {
        node_flash(p->kind);
    }
    if (p->done == 0) {
        hit_list_add(3, (HitObj *)&p->unk_28);
    }
    njPopMatrixEx();
    if ((p->kind & 1) == 0) {
        flags = 0x840000;
    } else {
        flags = 0x800000;
    }
    if (p->length > 0.0f) {
        sc[0] = p->length;
        sc[1] = p->length;
        angle = p->angle;
        for (i = 0; i < 4; i++) {
            njPushMatrixEx();
            njTranslate(0, p->arm[i].x, p->arm[i].y, p->arm[i].z - dist);
            sprite_draw_here_nearer(5.0f, flags | 2, 0x10608, (NJS_POINT2 *)sc, angle);
            njPopMatrixEx();
            angle = angle + 0x4000;
        }
    }
}
