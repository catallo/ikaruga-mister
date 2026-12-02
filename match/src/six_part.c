/* six_part.c: a model of six parts (six_part.h): the body at the work's three turns, two parts on its arms turning
   about it one each way by the angle, two parts on the side at the side place (one each way), and one part on top. */
#include "sdk.h"
#include "task.h"
#include "model.h"
#include "six_part.h"

extern void six_part_update(void *work);       /* 8C0CCBA0: the work's update (six_part_update.c) */

/* 8C0CCF94: makes the model's task (0x34 bytes, list 0): its work zeroed (the angles, the places, the flags) */
void six_part_make(void)
{
    SixPart *w = task_create(six_part_update, six_part_draw, 0x34, 0);

    if (w != 0) {
        w->unk_00 = 0;
        w->angle = 0;
        w->unk_24 = 0;
        w->side_x = 0.0f;
        w->unk_2c = 0.0f;
        w->unk_08[2] = 0;
        w->unk_08[1] = 0;
        w->unk_08[0] = 0;
        w->rot_z = 0;
        w->rot_y = 0;
        w->rot_x = 0;
        w->unk_20 = 0;
        w->unk_1c = 0;
        w->unk_18 = 0;
    }
}

/* 8C0CCA10: the model's draw: the body at the work's turns, 135 up its arm parts, 225 up the top part; its side parts
   turn about the body by the angle (one each way) and sit at the side place (one each way) */
void six_part_draw(void *work)
{
    SixPart *w = work;

    njPushMatrixEx();
    njTranslate(0, 0.0f, 0.0f, -16510.0f);
    njRotateY(0, w->rot_y);
    njRotateX(0, w->rot_x);
    njRotateZ(0, w->rot_z);
    model_draw(0x40000000, 0x90000);
    njPushMatrixEx();
    njTranslate(0, 0.0f, 0.0f, -10.0f);
    njPushMatrixEx();
    njRotateY(0, -w->angle);
    model_draw(0x40000000, 0x90001);
    njPopMatrixEx();
    njPushMatrixEx();
    njRotateY(0, w->angle);
    model_draw(0x40000000, 0x90002);
    njPopMatrixEx();
    njPopMatrixEx();
    njPushMatrixEx();
    njTranslate(0, 0.0f, 135.0f, 0.0f);
    njPushMatrixEx();
    njTranslate(0, -w->side_x, 0.0f, 0.0f);
    model_draw(0x40000000, 0x90003);
    njPopMatrixEx();
    njPushMatrixEx();
    njTranslate(0, w->side_x, 0.0f, 0.0f);
    model_draw(0x40000000, 0x90004);
    njPopMatrixEx();
    njPopMatrixEx();
    njTranslate(0, 0.0f, 225.0f, 0.0f);
    model_draw(0x40000000, 0x90005);
    njPopMatrixEx();
}
