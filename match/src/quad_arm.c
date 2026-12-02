/* quad_arm.c: a four-armed object's draw (its task is 0xA8 bytes, made by 8C0C8868 with update 8C0C838C). */
#include "sdk.h"
#include "model.h"
#include "quad_arm.h"

extern Float DAT_8c1143e8[4][3];            /* 8C1143E8: the four arms' places (12 bytes each) */

/* 8C0C8270: a four-armed object's draw. At its place (+0, turned about Y, and about X by its angle at +0x18): its model
   0x30000 (the nodes at +0xA4) drawn, then the 0x30006 model at the matrix +0x64; then, at the matrix +0x24, the four arms
   at 8C1143E8's places, each the 0x30003 model (its first and last with the 0x10000 bit) */
void quad_arm_draw(QuadArm *w)
{
    Sint32 i = 0;
    Float (*arm)[3] = DAT_8c1143e8;

    njPushMatrixEx();
    njTranslateEx((NJS_VECTOR *)w);
    njRotateY(0, 0x8000);
    njRotateX(0, w->angle_x);
    model_draw_nodes(0x40000001, 0x30000, w->nodes, w);
    njPopMatrixEx();

    njPushMatrixEx();
    njSetMatrix(0, &w->matrix_model);
    model_draw(0x40000001, 0x30006);
    njPopMatrixEx();

    njPushMatrixEx();
    njSetMatrix(0, &w->matrix_arms);
    do {
        Uint32 flags = 0x40000001;

        njPushMatrixEx();
        njTranslateEx((NJS_VECTOR *)arm);
        if (i == 0 || i == 3) {
            flags |= 0x10000;
        }
        model_draw(flags, 0x30003);
        njPopMatrixEx();
        i++;
        arm++;
    } while (i < 4);
    njPopMatrixEx();
}
