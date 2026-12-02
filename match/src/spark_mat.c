/* spark_mat.c: a spark drawn in a matrix (spark_mat.h): its make (spark_mat_make, with its random sizes, signs and angle),
   its update (spark_mat_update: its alpha falls, its scale and depth grow) and its draw (spark_mat_draw). */
#include "sdk.h"
#include "task.h"
#include "player.h"
#include "player_update.h"
#include "sprite.h"
#include "spark_mat.h"

extern Uint32 rand16(void);                             /* 8C079530 */
extern Float rand_f(void);                              /* 8C07954C: -1 to 1 */

/* 8C0CE73C: a spark at a matrix: its task (update 8C0CE6B4, draw 8C0CE638, list 4, work 0x20). Its alpha 0xFF, its sprite
   0x11000 + (rand16 & 15), its scale x (rand_f * 0.025 + 0.1, negated on an odd rand16), its scale y (rand_f * 0.0025 + 0.05,
   negated the same way), its angle rand16, its depth 0.5; its flags 0x21000000 with 0x870000 or 0x840000 by the ship's
   mode (bit 0x10 of its byte at +0x9E) */
void spark_mat_make(Uint32 side, Float (*matrix)[16])
{
    SparkMat *p;
    Uint32 colour;

    p = task_create(spark_mat_update, spark_mat_draw, 0x20, 4);
    if (p != 0) {
        p->matrix = matrix;
        p->alpha = 0xFF;
        p->sprite = (rand16() & 0xF) + 0x11000;
        p->scale.x = rand_f() * 0.025f + 0.1f;
        if ((rand16() & 1) != 0) {
            p->scale.x = p->scale.x * -1.0f;
        }
        p->scale.y = rand_f() * 0.0025f + 0.05f;
        if ((rand16() & 1) != 0) {
            p->scale.y = p->scale.y * -1.0f;
        }
        p->angle = rand16();
        p->z = 0.5f;
        p->frame = 0;
        p->flags = 0x21000000;
        colour = 0x870000;
        if ((ships_q[side & 0xFF]->mode & 0x10) != 0) {
            colour = 0x840000;
        }
        p->flags = p->flags | colour;
    }
}

/* 8C0CE6B4: the spark's update: under 0x34 its alpha it ends (task_end); else its alpha goes down by 0x33, its depth up by
   1.5, its frame counts (on odd frames its sprite is picked again: 0x11000 + rand16 & 15), and its scale grows (x by
   1.125, y by 1.5) */
void spark_mat_update(void *work)
{
    SparkMat *p;
    Uint16 frame;

    p = work;
    if (p->alpha < 0x34) {
        task_end(p);
    } else {
        p->alpha = p->alpha - 0x33;
        p->z = p->z * 1.5f;
        frame = p->frame;
        p->frame = frame + 1;
        if ((frame & 1) != 0) {
            p->sprite = (rand16() & 0xF) + 0x11000;
        }
        p->scale.x = p->scale.x * 1.125f;
        p->scale.y = p->scale.y * 1.5f;
    }
}

/* 8C0CE638: the spark's draw: its matrix, turned about y by its angle, its place at its depth, turned about x a half turn;
   its alpha in draw_color_a's top byte; its sprite drawn in the scene with its scale */
void spark_mat_draw(void *work)
{
    SparkMat *p;

    p = work;
    njPushMatrixEx();
    njSetMatrix(0, p->matrix);
    njRotateY(0, p->angle);
    njTranslate(0, 0.0f, 0.0f, p->z);
    njRotateX(0, 0x4000);
    ((Uint8 *)&draw_color_a)[3] = p->alpha;
    sprite_draw_3d(p->flags, p->sprite, &p->scale, 0);
    njPopMatrixEx();
}
