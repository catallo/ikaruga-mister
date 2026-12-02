/* boss2_arm.c: the second boss's two side pieces (boss2_arm_create makes one for each side; the boss's own end,
   boss2_free, closes its five node trees). A piece waits until the boss's timer starts (state 0), then falls and
   bounces on its place's floor (1; a bounce at a quarter of its speed, with sound 0x106 on the left side), is held
   up by the boss's hits (2) and, when its model has been drawn, falls away and spins (3, the task ends then). Its
   height is written to the boss at +0x164 by side, and the boss's byte at +2 + side is 1 while the height is over 2. */
#include "sdk.h"
#include "task.h"
#include "collide.h"
#include "object.h"
#include "model.h"
#include "obj_draw.h"
#include "sprite.h"
#include "sound.h"
#include "boss2_arm.h"

extern Float DAT_8c0e848c[5];                   /* 8C0E848C: the fall's factor by the boss's hurt count (0 to 4) */
extern HitPart DAT_8c0e8500[];                  /* 8C0E8500: the left piece's hit parts */
extern HitPart DAT_8c0e8590[];                  /* 8C0E8590: the right piece's hit parts */

/* 8C0A4954: the boss's end (its task header's routine): its five node trees (+0x354 to +0x364) are closed */
void boss2_free(void *work)
{
    Boss2Host *b = work;

    model_nodes_close((ModelNode *)b->obj[0]);
    model_nodes_close((ModelNode *)b->obj[1]);
    model_nodes_close((ModelNode *)b->obj[2]);
    model_nodes_close((ModelNode *)b->obj[3]);
    model_nodes_close((ModelNode *)b->obj[4]);
}

/* 8C0A4F90: a side piece's draw: its model in the boss's matrix, at its place (x, and z plus its height), hit
   object added to side 3, then its own y and its angles; its draw result is kept in +0x04 */
void boss2_arm_draw(void *work)
{
    Boss2Arm *a = work;

    njPushMatrixEx();
    njSetMatrix(0, &a->boss->matrix);
    njTranslate(0, a->x, 0.0f, a->z + a->height);
    hit_list_add(3, &a->hit);
    njTranslate(0, 0.0f, a->y, 0.0f);
    njRotateX(0, a->rot_x);
    njRotateY(0, a->rot_y);
    a->drawn = (Uint8)obj_model_draw(0x8000001, a->model, (DrawObj *)&a->hit);
    njPopMatrixEx();
}

/* 8C0A503C: a side piece's update: by its state (0 waits for the boss's timer; 1 falls and bounces; 2 is raised
   by the boss's hits and sinks by the boss's hurt factor; 3 falls away and spins), then its height goes to the boss */
void boss2_arm_update(void *work)
{
    Boss2Arm *a = work;
    Float tbl[5];
    Float k;

    tbl[0] = DAT_8c0e848c[0];
    tbl[1] = DAT_8c0e848c[1];
    tbl[2] = DAT_8c0e848c[2];
    tbl[3] = DAT_8c0e848c[3];
    tbl[4] = DAT_8c0e848c[4];
    k = tbl[a->boss->hurt];

    switch (a->state) {
    case 0:
        if (a->boss->timer_on) {
            a->state = 1;
        }
        break;
    case 1:
        a->vel = a->vel - 0.01f;
        a->height = a->height + a->vel;
        if (a->height < 0.0f) {
            a->height = -a->height;
            if (a->vel <= -0.035f) {
                a->vel = -a->vel * 0.25f;
                if (a->side == 0) {
                    snd_midi_play(0, 0x106);
                }
            } else {
                a->vel = 0.0f;
                a->height = 0.0f;
                a->state++;
            }
        }
        a->boss->height[a->side] = a->height;
        break;
    case 2:
        if (a->boss->hit_ab[a->side] == 0) {
            if (a->boss->closing == 0) {
                if (a->bounced == 0) {
                    if ((a->hit.flag & 3) == (a->hit.team & 3)) {
                        a->bounced = 1;
                        a->height = a->height + (k + 0.7f);
                        if (a->height > 19.5f) {
                            a->height = 19.5f;
                        }
                    }
                } else {
                    a->bounced = 0;
                }
            }
            if (a->height > 0.0f) {
                a->height = a->height - k;
            }
        } else {
            a->state = 3;
        }
        a->boss->high[a->side] = (a->height > 2.0f) ? 1 : 0;
        a->boss->height[a->side] = a->height;
        break;
    case 3:
        if (a->drawn != 0) {
            task_end(a);
            break;
        }
        a->vel = a->vel + 0.0075f;
        a->height = a->height + a->vel;
        a->rot_x = a->rot_x + 0x100;
        a->rot_y = a->rot_y + 0x200;
        break;
    }
}

/* 8C0A5248: makes a side piece (task boss2_arm_update, draw boss2_arm_draw, 0x68, list 3) for side 0 (left, across
   at -6.15, model 4:2, team 0x35) or 1 (right, 6.15, model 4:3, team 0x36); its hit object is made, its height is
   19.5 and its boss's level at its side is set to it */
void boss2_arm_create(Boss2Host *b, Sint32 side)
{
    Boss2Arm *a = task_create(boss2_arm_update, boss2_arm_draw, 0x68, 3);
    Uint8 team;
    HitPart *parts;

    if (a == 0) {
        return;
    }
    a->boss = b;
    if (side == 0) {
        a->x = -6.15f;
        a->model = 0x40002;
        team = 0x35;
        parts = DAT_8c0e8500;
    } else {
        a->x = 6.15f;
        a->model = 0x40003;
        team = 0x36;
        parts = DAT_8c0e8590;
    }
    obj_init(&a->hit, team, 800, 1, parts, parts);
    a->hit.kind = a->hit.kind | 2;
    a->y = 1.5f;
    a->z = 12.96f;
    a->height = 19.5f;
    a->rot_x = 0;
    a->rot_y = 0;
    a->vel = 0.0f;
    a->drawn = 0;
    a->side = (Uint8)side;
    b->height[side] = a->height;
    a->bounced = 0;
    a->state = 0;
}
