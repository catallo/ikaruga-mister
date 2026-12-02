/* boss_core.c: the boss core (boss_core.h): its make (boss_core_make), and its counter, a task on list 3 that counts the
   core's count to 4 while the stage's flag is set, and ends once the core's state is past 11 */
#include "sdk.h"
#include "task.h"
#include "script.h"
#include "game.h"
#include "model.h"
#include "boss_core.h"

/* 8C0B84DC: the counter's update (work: the core's pointer): ends the task when the core's state is above 11; else
   while stage flag 0x04 (the flags' byte 6) is set, the core's count goes up to 4 */
void boss_count_update(void *work)
{
    BossCore *c = *(BossCore **)work;

    if (U8(c->state) > 11) {
        task_end(work);
    } else if ((U8(stage_state_q.flags[6]) & 4) != 0 && c->count < 4) {
        c->count = c->count + 1;
    }
}

/* 8C0B852C: makes the counter for a core (task boss_count_update, list 3, work 4 bytes: the core) */
void boss_count_make(BossCore *core)
{
    BossCore **p = task_create(boss_count_update, 0, 4, 3);

    if (p != 0) {
        *p = core;
    }
}

extern void FUN_8c0b8554(void *work);                  /* 8C0B8554: the core's update (outside this file, not named yet) */
extern void FUN_8c0b8380(void *work);                  /* 8C0B8380: the core's draw (not named yet) */
extern void boss_core_end(void *work);                  /* 8C0B91B4: the core's end */
extern void FUN_8c0b826c(void);                        /* 8C0B826C: a hook of the core's model (not named yet) */
extern void boss_core_hook_mat_0f4(void);                        /* the model hooks below, at 8C0B8298 to 8C0B8364 */
extern void boss_core_hook_mat_134(void);
extern void boss_core_hook_mat_174(void);
extern void boss_core_hook_mat_1b4(void);
extern void boss_core_hook_mat_1f4(void);
extern void boss_core_hook_mat_234(void);
extern void boss_core_hook_mat_274(void);
extern void boss_core_hook_translate_y(void);
extern void boss_core_hook_mat_2b4(void);
extern void boss_core_hook_translate_z(void);
extern void boss_core_hook_translate_neg_z(void);
extern void FUN_8c0bb3ec(BossCore *c);                 /* 8C0BB3EC: makes the wheel on the core (not named yet) */
extern void FUN_8c0be04c(BossCore *c);                 /* 8C0BE04C: the core's last make step (not named yet) */

/* 8C0B91C0: makes the boss core (task FUN_8c0b8554 update, FUN_8c0b8380 draw, list 0, work 0x380): its state 0, its model
   (model_nodes_open 0x20001) with the hooks of its parts, its end, its place (0, 0, 22.5), its counts and flags; then its
   wheel is made and its last step done. The stage's word at 8C200E14 is cleared in any case */
void boss_core_make(void)
{
    BossCore *c = task_create(FUN_8c0b8554, FUN_8c0b8380, 0x380, 0);

    if (c != 0) {
        c->state = 0;
        c->nodes = model_nodes_open(0x20001);
        *(void (**)(void))((Uint8 *)c->nodes + 0x3B0) = FUN_8c0b826c;
        *(void (**)(void))((Uint8 *)c->nodes + 0x3C4) = boss_core_hook_mat_0f4;
        *(void (**)(void))((Uint8 *)c->nodes + 0x25C) = boss_core_hook_mat_134;
        *(void (**)(void))((Uint8 *)c->nodes + 0x270) = boss_core_hook_mat_174;
        *(void (**)(void))((Uint8 *)c->nodes + 0x284) = boss_core_hook_mat_1b4;
        *(void (**)(void))((Uint8 *)c->nodes + 0x298) = boss_core_hook_mat_1f4;
        *(void (**)(void))((Uint8 *)c->nodes + 0x2AC) = boss_core_hook_mat_234;
        *(void (**)(void))((Uint8 *)c->nodes + 0x2C0) = boss_core_hook_mat_274;
        *(void (**)(void))((Uint8 *)c->nodes + 0x2D4) = boss_core_hook_translate_y;
        *(void (**)(void))((Uint8 *)c->nodes + 0x2E8) = boss_core_hook_mat_2b4;
        *(void (**)(void))((Uint8 *)c->nodes + 0x310) = boss_core_hook_translate_z;
        *(void (**)(void))((Uint8 *)c->nodes + 0x324) = boss_core_hook_translate_neg_z;
        ((Task *)c - 1)->end = boss_core_end;
        c->unk_3e = 0;
        c->unk_3d = 0;
        c->unk_40 = 0xFF;
        c->unk_41 = 0;
        c->pos[0] = 0.0f;
        c->pos[1] = 0.0f;
        c->pos[2] = 22.5f;
        c->unk_10 = 0;
        c->unk_14 = 0;
        c->unk_0c = 0;
        c->unk_2b = 0;
        c->flag_29 = 1;
        c->unk_2a = 0;
        c->unk_34 = 0;
        c->unk_378 = 0.0f;
        c->unk_37c = 0.0f;
        c->flag_26 = 1;
        FUN_8c0bb3ec(c);
        c->flag_27 = 1;
        FUN_8c0be04c(c);
    }
    *(Sint32 *)0x8C200E14 = 0;
}
