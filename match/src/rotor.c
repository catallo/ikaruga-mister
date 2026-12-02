/* rotor.c: the rotor (rotor.h). rotor_make makes it (list 3, work 0x154): its update rotor_update (rotor_update.c) and
   its draw rotor_draw, which places its model at its place less the camera's distance, turns it about its axes, and
   draws its own model and its sub-model (in the matrix it keeps at +0xD0). rotor_settle brings the recoil counters
   back to 0 on even frames. */
#include "sdk.h"
#include "task.h"
#include "camera.h"
#include "game.h"
#include "model.h"
#include "rotor.h"
/* 8C0B530C: makes the rotor (rotor_draw, list 3, work 0x154), its go and fade clear (the byte at +4 is 0) */
void rotor_make(void)
{
    Rotor *w = task_create(rotor_update, rotor_draw, 0x154, 3);

    if (w != 0) {
        w->state = 0;
    }
}

/* 8C0B4110: the rotor's draw. Its place (less the camera's distance) and its turn about X; unless it is fading, its
   own model (0x40003: drawn with the material's alpha when the alpha is under 1); its turns about X, Y and Z, its
   matrix kept, its own model (0x40002) turned by spin; and, while sub_count is under 16, its sub-model (0x40006) turned
   by spin_b, its matrix kept at +0xD0. */
void rotor_draw(void *work)
{
    Rotor *w = work;

    njPushMatrixEx();
    njTranslate(0, w->pos.x, w->pos.y, w->pos.z - (Float)DAT_8c1e7e90->dist);
    njRotateX(0, 0x4000);
    if (w->fade == 0) {
        if (w->alpha < 1.0f) {
            draw_material_a.a = w->alpha;
            model_draw(0x20000002, 0x40003);
        } else {
            model_draw(2, 0x40003);
        }
    }
    njRotateX(0, w->rot[0]);
    njRotateY(0, w->rot[1]);
    njRotateZ(0, w->rot[2]);
    njGetMatrix(&w->matrix);
    njPushMatrixEx();
    njRotateY(0, w->spin);
    model_draw(1, 0x40002);
    njPopMatrixEx();
    if (w->sub_count < 0x10) {
        njPushMatrixEx();
        njRotateY(0, w->spin_b);
        njGetMatrix(&w->matrix2);
        model_draw(1, 0x40006);
        njPopMatrixEx();
    }
    njPopMatrixEx();
}

/* 8C0B4258: the rotor's three recoil counters go back to 0 by 1 on even frames (g_frame_run's bit 0 clear); the
   first two and the third in the same way (a count above 0 goes down, one below 0 goes up) */
void rotor_settle(Rotor *w)
{
    Sint32 v;

    if ((g_frame_run & 1) == 0) {
        v = w->recoil[0];
        if (v < 1) {
            if (v < 0) {
                w->recoil[0] = v + 1;
            }
        } else {
            w->recoil[0] = v - 1;
        }
        v = w->recoil[1];
        if (v < 1) {
            if (v < 0) {
                w->recoil[1] = v + 1;
            }
        } else {
            w->recoil[1] = v - 1;
        }
        v = w->recoil[2];
        if (0 < v) {
            w->recoil[2] = v - 1;
            return;
        }
        if (v < 0) {
            w->recoil[2] = v + 1;
        }
    }
}
