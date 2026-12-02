/* quad_arm_make.c: makes a four-armed object (quad_arm.c's draw): its task is 0xA8 bytes, its update 8C0C838C, its nodes
   the model 0x30000's, and two of the nodes' before routines are set. */
#include "sdk.h"
#include "task.h"
#include "model.h"
#include "sound.h"
#include "flash.h"
#include "fig8_more.h"
#include "quad_arm_make.h"

extern Uint32 g_frame_run;                  /* 8C174E04: the frame counter (its low 3 bits pick the flash's place) */
extern Uint8 stage_state_q[];               /* 8C1E7D24: the stage's state (byte 0x32: holds the opening back) */
extern Uint8 *DAT_8c1e7e90;                 /* 8C1E7E90: the camera's work (its first byte: on) */
extern Sint32 rand16(void);                 /* 8C079530 */
extern Float rand_f(void);                  /* 8C07954C */
extern void players_dec_26(void);           /* 8C08260C */
extern void quad_arm_draw(void *work);     /* 8C0C8270: its draw (quad_arm.c) */

/* the work of a four-armed object, as its update uses it (0xA8 bytes, its task header before it) */
typedef struct QuadArmUpd {
    NJS_POINT3 pos;                 /* +0x00: its place */
    NJS_POINT3 vel;                 /* +0x0C: the place before the step, then the step made */
    Sint32 angle_x;                 /* +0x18: its turn about X (0x1000 to 0 as it opens) */
    Sint8 port;                     /* +0x1C: the sound port of the arrival's sound (0x103), -1 none */
    Uint8 state;                    /* +0x1D: 0 waits 400 frames, 1 comes in, 2 opens */
    Uint16 timer;                   /* +0x1E: frames */
    Sint32 t;                       /* +0x20: the progress of the state */
} QuadArmUpd;

/* 8C0C8840: node 1's before routine: the current matrix into the work's +0x24 */
void quad_arm_node1_matrix(void *work)
{
    njGetMatrix((NJS_MATRIX *)((Uint8 *)work + 0x24));
}

/* 8C0C884C: node 20's before routine: the current matrix into the work's +0x64 */
void quad_arm_node20_matrix(void *work)
{
    njGetMatrix((NJS_MATRIX *)((Uint8 *)work + 0x64));
}

/* 8C0C8858: the object's end: its model nodes (+0xA4) closed */
void quad_arm_end(void *work)
{
    model_nodes_close(*(ModelNode **)((Uint8 *)work + 0xA4));
}

/* 8C0C838C: a four-armed object's update. State 0 waits 400 frames (then the sound 0x104). State 1 comes in: its progress
   (up 0x2E a frame) sets its y from -200 to 42.5 by njSin, and, past 0x2000, its z from -16510 to -16548 by njCos; at
   0x4000 it is placed, the sound 0x103 starts (its port kept) and the progress restarts. State 2 opens it: the progress
   (up 0x9A) sets the angle (0x1000 times its cosine's half) and, at 0x8000 (when the stage's byte +0x32 is clear), the
   camera is switched on, the figure-eight controller made (of the port's kind), players_dec_26 called and the task ends.
   Then its step is what it moved; while coming in under 0x3000 a flash leaves every other frame (from one of four places
   by the frame counter, the speed by the progress, the step 4, 10 or 17) */
void quad_arm_update(void *work)
{
    QuadArmUpd *w = work;
    NJS_POINT3 vel;
    NJS_POINT3 pos;
    Float size;
    Float f;
    Sint32 step;
    Sint32 sp;
    Uint32 phase;

    w->vel.x = w->pos.x;
    w->vel.y = w->pos.y;
    w->vel.z = w->pos.z;
    if (w->state == 0) {
        if (w->timer >= 400) {
            snd_midi_play(0, 0x104);
            w->state++;
        }
    } else if (w->state == 1) {
        w->t += 0x2E;
        if (w->t < 0x4000) {
            f = njSin(w->t);
            w->pos.y = (1.0f - f) * -200.0f + f * 42.5f;
            if (w->t > 0x2000) {
                f = njCos((w->t - 0x2000) * 4);
                w->pos.z = (1.0f - (f * 0.5f + 0.5f)) * -38.0f + -16510.0f;
            }
        } else {
            w->pos.y = 42.5f;
            w->pos.z = -16548.0f;
            w->port = snd_shot_play(0, 0x103);
            w->t = 0;
            w->state++;
        }
    } else if (w->state == 2) {
        w->t += 0x9A;
        if (w->t < 0x8000) {
            f = njCos(w->t);
            w->angle_x = (Sint32)((f * 0.5f + 0.5f) * 4096.0f);
        } else if (stage_state_q[0x32] == 0) {
            *DAT_8c1e7e90 = 1;
            fig8_make(w->port);
            players_dec_26();
            task_end(w);
        }
    }
    w->vel.x = w->pos.x - w->vel.x;
    w->vel.y = w->pos.y - w->vel.y;
    w->vel.z = w->pos.z - w->vel.z;
    if (w->state == 1 && w->t < 0x3000) {
        vel.x = rand_f() * 0.25f + w->vel.x;
        vel.y = w->vel.y;
        vel.z = w->vel.z + (rand_f() * 0.1f + 0.25f);
        if (w->t > 0x2800) {
            size = rand_f() * 0.05f + 0.2f;
        } else {
            size = rand_f() * 0.1f + 0.35f;
        }
        pos.z = w->pos.z + 20.0f;
        if (w->t > 0x2800) {
            step = 4;
        } else if (w->t > 0x1800) {
            step = 10;
        } else {
            step = 17;
        }
        phase = g_frame_run & 7;
        if (phase == 0) {
            pos.x = w->pos.x - 5.0f;
            pos.y = w->pos.y + 25.0f;
            sp = rand16();
            flash_create(17, &pos, &vel, sp, (rand16() & 127) - 64, step, 15, 0.0f, 0.975f, size);
        } else if (phase == 2) {
            pos.x = w->pos.x - 15.0f;
            pos.y = w->pos.y + 25.0f;
            sp = rand16();
            flash_create(17, &pos, &vel, sp, (rand16() & 127) - 64, step, 15, 0.0f, 0.975f, size);
        } else if (phase == 4) {
            pos.x = w->pos.x + 5.0f;
            pos.y = w->pos.y + 25.0f;
            sp = rand16();
            flash_create(17, &pos, &vel, sp, (rand16() & 127) - 64, step, 15, 0.0f, 0.975f, size);
        } else if (phase == 6) {
            pos.x = w->pos.x + 15.0f;
            pos.y = w->pos.y + 25.0f;
            sp = rand16();
            flash_create(17, &pos, &vel, sp, (rand16() & 127) - 64, step, 15, 0.0f, 0.975f, size);
        }
    }
    w->timer++;
}

/* 8C0C8868: makes a four-armed object: at (0, -200, -16510), turned 0x1000 about X, its nodes (model 0x30000) with the
   before routines of nodes 1 and 20 set, the task's end 8C0C8858 */
void quad_arm_make(void)
{
    Uint8 *w = task_create(quad_arm_update, quad_arm_draw, 0xA8, 0);

    if (w != 0) {
        ModelNode *nodes = model_nodes_open(0x30000);

        *(ModelNode **)(w + 0xA4) = nodes;
        /* the nodes' before routines and the task's end (quad_arm_node1_matrix, quad_arm_node20_matrix, quad_arm_end):
           by their addresses on the SH-4, as the game stores them (the test compares the values); by name natively,
           where those addresses hold no code that runs */
#ifdef __MWERKS__
        nodes[1].before = (void (*)(void *))0x8C0C8840;
        nodes[20].before = (void (*)(void *))0x8C0C884C;
        ((Task *)w - 1)->end = (void (*)(void *))0x8C0C8858;
#else
        nodes[1].before = quad_arm_node1_matrix;
        nodes[20].before = quad_arm_node20_matrix;
        ((Task *)w - 1)->end = quad_arm_end;
#endif
        w[0x1D] = 0;
        *(Float *)(w + 0x00) = 0.0f;
        *(Float *)(w + 0x04) = -200.0f;
        *(Float *)(w + 0x08) = -16510.0f;
        *(Sint32 *)(w + 0x18) = 0x1000;
        w[0x1C] = 0xFF;
        *(Sint16 *)(w + 0x1E) = 0;
        *(Sint32 *)(w + 0x20) = 0;
    }
}
