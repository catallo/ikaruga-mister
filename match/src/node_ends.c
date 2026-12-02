/* node_ends.c: the task ends of five objects, each closing its model's node tree when its task is removed: the boss
   core (its nodes at +0x38), a stage 4 gun (+0x6C), a stage 4 pod and a stage 4 arm (+0x6C), and the big boss (+0x678). */
#include "sdk.h"
#include "model.h"
#include "boss_core.h"
#include "stage4_gun.h"
#include "stage4_pod.h"
#include "stage4_arm.h"
#include "big_boss.h"

/* 8C0B91B4: the boss core's end: model_nodes_close of its node tree */
void boss_core_end(void *work)
{
    BossCore *c = work;

    model_nodes_close(c->nodes);
}

/* 8C0BC654: a stage 4 gun's end: model_nodes_close of its node tree */
void stage4_gun_end(void *work)
{
    Stage4Gun *g = work;

    model_nodes_close(g->nodes);
}

/* 8C0BCA68: a stage 4 pod's end: model_nodes_close of its node tree */
void stage4_pod_end(void *work)
{
    Stage4Pod *p = work;

    model_nodes_close(p->nodes);
}

/* 8C0BCEEC: a stage 4 arm's end: model_nodes_close of its node tree */
void stage4_arm_end(void *work)
{
    Stage4Arm *a = work;

    model_nodes_close(a->nodes);
}

/* 8C0BE038: the big boss's end: model_nodes_close of its node tree */
void big_boss_end(void *work)
{
    BigBoss *b = work;

    model_nodes_close(b->nodes);
}
