/* gate.c: the two gates of the stage, each drawn by its own task (gate.h): gate_a is three pairs of models in a row
   in front, and ends when the stage has passed 1300; gate_b is three models, and ends when the stage has passed 900.
   gate_make starts both. The stage's place is stage_state_q's (title.h) at +0x40. */
#include "sdk.h"
#include "task.h"
#include "model.h"
#include "title.h"
#include "gate.h"

#define STAGE_POS (*(Float *)((Uint8 *)&stage_state_q + 0x40))   /* stage_pos: where the stage is */

/* 8C0B1EC0: gate_a's draw (its task's draw): three times a model 0x90000 and then 0x90001, each 80 further back, in a
   row from (0, 115, -700) */
void gate_a_draw(void *work)
{
    Sint32 i;

    njPushMatrixEx();
    njTranslate(0, 0.0f, 115.0f, -700.0f);
    for (i = 0; i < 3; i++) {
        model_draw(0x40000000, 0x90000);
        njTranslate(0, 0.0f, 0.0f, -80.0f);
        model_draw(0x40000000, 0x90001);
        njTranslate(0, 0.0f, 0.0f, -80.0f);
    }
    njPopMatrixEx();
}

/* 8C0B1F60: gate_a's update: ends once the stage's place is 1300 or more */
void gate_a_update(void *work)
{
    if (1300.0f <= STAGE_POS) {
        task_end(work);
    }
}

/* 8C0B1F88: gate_b's draw: the models 0x80000 (at the origin), 0x80001 (400 further back) and 0x80002 (at (0, 115,
   -620)), each drawn with its own matrix */
void gate_b_draw(void *work)
{
    njPushMatrixEx();
    model_draw(0x40000000, 0x80000);
    njPopMatrixEx();

    njPushMatrixEx();
    njTranslate(0, 0.0f, 0.0f, -400.0f);
    model_draw(0x40000000, 0x80001);
    njPopMatrixEx();

    njPushMatrixEx();
    njTranslate(0, 0.0f, 115.0f, -620.0f);
    model_draw(0x40000000, 0x80002);
    njPopMatrixEx();
}

/* 8C0B2030: gate_b's update: ends once the stage's place is 900 or more */
void gate_b_update(void *work)
{
    if (900.0f <= STAGE_POS) {
        task_end(work);
    }
}

/* 8C0B2058: starts both gates' tasks (list 0, no work) */
void gate_make(void)
{
    task_create(gate_b_update, gate_b_draw, 0, 0);
    task_create(gate_a_update, gate_a_draw, 0, 0);
}
