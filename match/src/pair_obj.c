/* pair_obj.c: the big object of stage 1's pair (pair_create makes two, pair_draw draws them): it turns toward the
   ship, shows 19 places (or 1) of its model, is moved by a routine of its own (the table at 8C0E16A4) and, when its
   hit points are gone, bursts; the controller's count (+0x1C0) goes down and, while the stage is before 1850 and
   its count is 0, it is made again from its own spec. */
#include "sdk.h"
#include "task.h"
#include "game.h"
#include "script.h"
#include "aim.h"
#include "sound.h"
#include "motion.h"
#include "model.h"
#include "body.h"
#include "spray.h"
#include "ikmath.h"
#include "pair_fx.h"
#include "pair_obj.h"

extern void stage_bar_set(void *ev);                /* 8C08FF98 */
extern Sint32 rand16(void);                         /* 8C079530 */
extern Float DAT_8c0e1558[19][4];                   /* 8C0E1558: the 19 places of the model's parts (16 bytes each) */
extern Float DAT_8c0e1688[4];                       /* 8C0E1688: the one place */
extern Sint32 DAT_8c0e1694[2];                      /* 8C0E1694: hit parts */
extern Sint32 DAT_8c0e169c[2];                      /* 8C0E169C: hit parts */
extern void (*DAT_8c0e16a4[2])(void *);             /* 8C0E16A4: the routines that move a big object (not named) */

/* 8C097438: a big object's end: its nodes closed */
void big_end(void *work)
{
    BigObj *o = work;

    model_nodes_close(o->nodes);
}

/* 8C0971D4: a big object's update. Without hit points: its sounds stopped, its kill burst, the controller's count
   down (if it has one; or its parent told) and, while its +0x6C is 0 and the stage is before 1850, a new one from its
   own spec with the controller; it ends. Else it turns toward the ship (with no parent), its 19 places (state 0) or one
   (state 1) are set about its place and angle, its own move runs, its sound follows it and its motion goes on. */
void big_update(void *work)
{
    BigObj *o = work;
    BigObj *n;
    Uint8 i;

    stage_bar_set(&o->hit);
    if (o->parent != 0 && ((Task *)o->parent)[-1].dying != 0) {
        o->parent = 0;
    }
    if (o->owner != 0 && ((Task *)o->owner)[-1].dying != 0) {
        o->owner = 0;
    }
    if (o->hit.hp == 0) {
        snd_midi_stop(o->shot);
        snd_shot_stop(o->midi);
        kill_fx_b(0, (Uint8 *)&o->hit, &o->pos, &o->move, 1.0f, 50);
        snd_shot_play(&o->pos, 13);
        if (o->parent != 0) {
            o->parent[1] = 1;
        } else if (o->owner != 0) {
            (*o->owner)--;
            if (o->count == 0 && stage_state_q.pos < 1850.0f) {
                ((Uint8 *)o->spec)[0x3E]++;
                n = big_make(o->spec);
                n->owner = o->owner;
            }
        }
        task_end(o);
    } else {
        if (o->parent == 0) {
            o->ang[1] = aim_turn_to(2, &o->pos.x, o->ang[1], o->turn);
        }
        if (o->state == 0) {
            njPushMatrixEx();
            njTranslate(0, o->pos.x, o->pos.y, 0.0f);
            njRotateZ(0, o->ang[1]);
            for (i = 0; i < 19; i++) {
                njPushMatrixEx();
                njCalcPointEx((NJS_POINT3 *)DAT_8c0e1558[i], &o->arm[i]);
                njPopMatrixEx();
            }
            njPopMatrixEx();
        } else if (o->state == 1) {
            njPushMatrixEx();
            njTranslate(0, o->pos.x, o->pos.y, 0.0f);
            njRotateZ(0, o->ang[1]);
            njCalcPointEx((NJS_POINT3 *)DAT_8c0e1688, &o->arm[0]);
            njPopMatrixEx();
        }
        o->step(o);
        if (o->midi != -1) {
            snd_shot_move(o->midi, &o->arm[0]);
        }
        motion_step(1, 0x30002, 2, &o->frame, 1.0f);
    }
}

/* 8C09744C: makes a big object (task big_update, draw pair_draw, 0x1C8 bytes, list 3, end big_end) from a spec of
   0x40 bytes: its hit object (part_make: 120 hit points), the spec copied to +0x80 (its byte 0x3E to +0x6C), a
   random angle for its beam, its routine from the table by the spec's byte 0x3F and the nodes of its model, with
   the model of the form by its state (+0x68: the work is not cleared there). Returns it (0 with no memory). */
BigObj *big_make(Uint32 *spec)
{
    BigObj *o;
    Sint32 i;

    o = task_create(big_update, pair_draw, 0x1C8, 3);
    if (o != 0) {
        ((Task *)o)[-1].end = big_end;
        part_make((Uint8 *)o, (Sint32 *)spec, 120, (Sint32)DAT_8c0e1694, (Sint32)DAT_8c0e169c);
        o->parent = 0;
        o->owner = 0;
        o->unk_69 = 0;
        o->midi = -1;
        o->shot = -1;
        o->unk_70 = 0;
        o->move.z = 0.0f;
        o->move.y = 0.0f;
        o->move.x = 0.0f;
        o->frame = 0.0f;
        o->turn = 0;
        for (i = 0; i < 16; i++) {
            o->spec[i] = spec[i];
        }
        o->spec_ptr = o->spec;
        o->count = ((Uint8 *)spec)[0x3E];
        o->length = 0.0f;
        o->angle = rand16();
        DAT_8c0e16a4[((Uint8 *)o->spec)[0x3F]](o);
        o->nodes = model_nodes_open(0x30002);
        if (o->state == 0) {
            o->nodes[7].before = (void (*)(void *))pair_model_a;
        } else if (o->state == 1) {
            o->nodes[7].before = (void (*)(void *))pair_model_b;
        }
    }
    return o;
}
