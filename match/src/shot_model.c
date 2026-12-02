/* shot_model.c: the shots that carry a model. shot_model_make makes one (task shot_model_update, draw FUN_8c0a9540,
   list 3) from a spec: its model's nodes (model_nodes_open 0x30000), its end (shot_model_end), its part (part_make
   from the spec, 120 units), its places and its state; the caller's extra bytes are its block at +0x184. */
#include "sdk.h"
#include "task.h"
#include "model.h"
#include "sound.h"
#include "stage_bar.h"
#include "bullet.h"
#include "spray.h"
#include "script.h"
#include "motion.h"
#include "shot_model.h"

extern void FUN_8c0a9540(void *work);                 /* 8C0A9540: the shot's draw (not named yet) */
extern void *task_create(void (*update)(void *), void (*draw)(void *), long size, long list);
extern void part_make(Uint8 *work, Sint32 *src, Uint32 p3, Sint32 p4, Sint32 p5);   /* 8C093C3C */
extern Uint32 rand16(void);
extern Uint8 DAT_8c0e8778[];                          /* 19 points of 16 bytes: the ring the shot's nodes are at */
extern Uint8 DAT_8c0e88a8[];                          /* the one point of a shot with one node */

/* 8C0A96F8: a shot with a model: its update. Its stage event (+0x28) is set each step (stage_bar_set). When its
   count (+0x30) is zero it bursts (bullet_burst_a, piece_burst 50 pieces, chain_add for its colour and pair) and
   ends with its one-shot sound. Otherwise its places are placed on its model (+0x6A 0: the 19 nodes of the ring,
   1: the one node) turned by its angle (+0x20); its update (+0x17C) runs; if that returns 0 the one-shot is moved
   with its place (unless its port is -1) and its motion steps; if it returns 1 the shot ends */
void shot_model_update(void *work)
{
    Uint8 *w = work;

    stage_bar_set(w + 0x28);
    if (*(Uint16 *)(w + 0x30) == 0) {
        bullet_burst_a((NJS_POINT3 *)(w + 4), (NJS_POINT3 *)(w + 0x10));
        piece_burst(5.0f, w + 0x28, (NJS_POINT3 *)(w + 4), 50, 0.75f, 0.25f);
        chain_add((w[0x2B] & 8) != 0, w[0x2A] & 3, (NJS_POINT3 *)(w + 4));
        task_end(w);
        snd_shot_play((NJS_POINT3 *)(w + 4), 0xD);
    } else {
        if (w[0x6A] == 0) {
            Uint8 *src = DAT_8c0e8778;
            Uint8 *dst = w + 0x88;
            Uint8 i = 0;

            njPushMatrixEx();
            njTranslate(0, *(Float *)(w + 4), *(Float *)(w + 8), 0.0f);
            njRotateZ(0, *(Angle *)(w + 0x20));
            do {
                njPushMatrixEx();
                njCalcPointEx((NJS_VECTOR *)src, (NJS_VECTOR *)dst);
                njPopMatrixEx();
                i = i + 1;
                dst = dst + 12;
                src = src + 16;
            } while (i < 19);
            njPopMatrixEx();
        } else if (w[0x6A] == 1) {
            njPushMatrixEx();
            njTranslate(0, *(Float *)(w + 4), *(Float *)(w + 8), 0.0f);
            njRotateZ(0, *(Angle *)(w + 0x20));
            njCalcPointEx((NJS_VECTOR *)DAT_8c0e88a8, (NJS_VECTOR *)(w + 0x88));
            njPopMatrixEx();
        }
        if ((*(Sint32 (**)(void *))(w + 0x17C))(w) == 0) {
            if (*(Sint8 *)(w + 0x68) != -1) {
                snd_shot_move(*(Sint8 *)(w + 0x68), (NJS_POINT3 *)(w + 0x88));
            }
            motion_step(1, 0x30000, 2, (Float *)(w + 0x84), 1.0f);
        } else {
            task_end(w);
        }
    }
}

/* 8C0A98B4: a shot's end: stops its two sounds (the one-shot port at +0x68, the MIDI port at +0x69) and closes
   its model's nodes */
void shot_model_end(void *work)
{
    Uint8 *w = work;

    snd_shot_stop(*(Sint8 *)(w + 0x68));
    snd_midi_stop(*(Sint8 *)(w + 0x69));
    model_nodes_close(*(ModelNode **)(w + 0x178));
}

/* 8C0A98F4: makes a shot from the spec (which its part is made from, and whose fields its places point at), with
   extra bytes after its work (its block at +0x184); its state starts at zero and its kind byte (the spec's +0x3F)
   is copied from the spec. Returns the shot (0 when there is no room) */
Uint8 *shot_model_make(Uint8 *spec, Uint32 extra)
{
    Uint8 *w = task_create(shot_model_update, FUN_8c0a9540, 0x184 + extra, 3);

    if (w != 0) {
        *(void **)(w + 0x178) = model_nodes_open(0x30000);
        *(void (**)(void *))(w - 0xC) = shot_model_end;
        part_make(w, (Sint32 *)spec, 120, 0x8C0E88B4, 0x8C0E88BC);
        *(Uint8 **)(w + 0x180) = w + 0x184;
        w[0x6B] = 0;
        *(Sint32 *)(w + 0x70) = 0;
        *(Float *)(w + 0x18) = 0.0f;
        *(Float *)(w + 0x14) = 0.0f;
        *(Float *)(w + 0x10) = 0.0f;
        *(Uint8 **)(w + 0x78) = spec + 0x38;
        *(Uint8 **)(w + 0x7C) = spec + 0x18;
        *(Float *)(w + 0x84) = 0.0f;
        *(Uint8 **)(w + 0x80) = spec;
        *(Float *)(w + 0x170) = 0.0f;
        *(Sint32 *)(w + 0x174) = rand16();
        w[0x6A] = (*(Uint8 **)(w + 0x78))[7];
        *(Sint8 *)(w + 0x68) = -1;
        *(Sint8 *)(w + 0x69) = -1;
        if (w[0x6A] == 1) {
            ModelNode *n = *(ModelNode **)(w + 0x178);
            /* the node's draw, shot_node_draw (8C0A9510): by its address on the SH-4, as the game stores it (the test
               compares the value); by name natively, where that address holds no code that runs */
#ifdef __MWERKS__
            *(void **)((Uint8 *)n + 0x90) = (void *)0x8C0A9510;
#else
            *(void **)((Uint8 *)n + 0x90) = (void *)shot_node_draw;
#endif
        }
    }
    return w;
}

/* 8C0A9510: a one-node shot's node draw (shot_model_make puts it in the node's +0x90): the bank 3 model 1, with the
   flags' 0x10000 bit set when the spec's byte (the pointer at +0x78) is not 0 */
void shot_node_draw(void *work)
{
    Uint8 *spec = *(Uint8 **)((Uint8 *)work + 0x78);
    Uint32 f;

    if (*spec != 0) {
        f = 0x10000;
    } else {
        f = 0;
    }
    model_draw(f | 1, 0x30001);
}
