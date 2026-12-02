/* part_node_hooks.c: the node hooks of the stage 4 parts and of the boss core (boss_core.c): each is a model node's hook,
   called with its owner's work. The owner's matrices are got into memory (njGetMatrix) or its place is moved along Y
   or Z (njTranslate, with no matrix given: the current one). Each hook is a separate entry of the game's code. */
#include "sdk.h"
#include "model.h"
#include "boss_core.h"
#include "stage4_set.h"

/* 8C0B8244: a stage 4 part's node hook when its gun 0 is turned off: the part's matrix at +0x2F4 is got */
void stage4_part_hook_mat_2f4(void *work)
{
    Stage4Part *p = work;

    njGetMatrix(&p->mat_2f4);
}

/* 8C0B8258: a stage 4 part's node hook when its gun 1 is turned off: the part's matrix at +0x334 is got */
void stage4_part_hook_mat_334(void *work)
{
    Stage4Part *p = work;

    njGetMatrix(&p->mat_334);
}

/* 8C0B8298: the boss core's node hook: the matrix at +0xF4 is got */
void boss_core_hook_mat_0f4(void *work)
{
    njGetMatrix((NJS_MATRIX *)((Uint8 *)work + 0xF4));
}

/* 8C0B82A8: the boss core's node hook: the matrix at +0x134 is got */
void boss_core_hook_mat_134(void *work)
{
    njGetMatrix((NJS_MATRIX *)((Uint8 *)work + 0x134));
}

/* 8C0B82BC: the boss core's node hook: the matrix at +0x174 is got */
void boss_core_hook_mat_174(void *work)
{
    njGetMatrix((NJS_MATRIX *)((Uint8 *)work + 0x174));
}

/* 8C0B82D0: the boss core's node hook: the matrix at +0x1B4 is got */
void boss_core_hook_mat_1b4(void *work)
{
    njGetMatrix((NJS_MATRIX *)((Uint8 *)work + 0x1B4));
}

/* 8C0B82E4: the boss core's node hook: the matrix at +0x1F4 is got */
void boss_core_hook_mat_1f4(void *work)
{
    njGetMatrix((NJS_MATRIX *)((Uint8 *)work + 0x1F4));
}

/* 8C0B82F8: the boss core's node hook: the matrix at +0x234 is got */
void boss_core_hook_mat_234(void *work)
{
    njGetMatrix((NJS_MATRIX *)((Uint8 *)work + 0x234));
}

/* 8C0B830C: the boss core's node hook: the matrix at +0x274 is got */
void boss_core_hook_mat_274(void *work)
{
    njGetMatrix((NJS_MATRIX *)((Uint8 *)work + 0x274));
}

/* 8C0B8320: the boss core's node hook: the matrix at +0x2B4 is got */
void boss_core_hook_mat_2b4(void *work)
{
    njGetMatrix((NJS_MATRIX *)((Uint8 *)work + 0x2B4));
}

/* 8C0B8334: the boss core's node hook: the current matrix is moved by the core's y (+0x378), x and z 0 */
void boss_core_hook_translate_y(void *work)
{
    BossCore *c = work;

    njTranslate(0, 0.0f, c->unk_378, 0.0f);
}

/* 8C0B834C: the boss core's node hook: the current matrix is moved by the core's z (+0x37C), x and y 0 */
void boss_core_hook_translate_z(void *work)
{
    BossCore *c = work;

    njTranslate(0, 0.0f, 0.0f, c->unk_37c);
}

/* 8C0B8364: the boss core's node hook: the current matrix is moved by the core's z (+0x37C) turned round, x and y 0 */
void boss_core_hook_translate_neg_z(void *work)
{
    BossCore *c = work;

    njTranslate(0, 0.0f, 0.0f, -c->unk_37c);
}
