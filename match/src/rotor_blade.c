/* rotor_blade.c: a rotor's blade (rotor_blade.h). Its update: it ends when the rotor is dying; else at state 0, once the
   rotor's go is set, it makes two pieces (FUN_8c0b5794) at places by its variant, then state 1 waits for the rotor's fade
   and state 2 ends it; its angle is the rotor's base plus its offset. Its draw: its model in the rotor's matrix. */
#include "sdk.h"
#include "task.h"
#include "model.h"
#include "rotor_blade.h"

extern Sint32 FUN_8c0b5794(void *work, Float a, Float b);   /* 8C0B5794: makes a piece at the blade (not named yet) */

/* 8C0B53C4: a rotor blade's update. Its rotor's header dying: the blade ends. Else its state: 0 once the rotor's go
   is set makes its two pieces (variant 0: at (15, -6) and (27, -6); variant 1: at (9, 6) and (21, 6)) and goes to 1;
   1 goes to 2 when the rotor's fade is set; 2 ends. Its angle is the rotor's blade_base plus its offset */
void rotor_blade_update(void *work)
{
    RotorBlade *w = work;
    Rotor *p = w->rotor;

    if (((Task *)p - 1)->dying == 0) {
        if (w->state == 0) {
            if (p->go != 0) {
                if (w->variant == 0) {
                    w->part[0] = FUN_8c0b5794(w, 15.0f, -6.0f);
                    w->part[1] = FUN_8c0b5794(w, 27.0f, -6.0f);
                } else if (w->variant == 1) {
                    w->part[0] = FUN_8c0b5794(w, 9.0f, 6.0f);
                    w->part[1] = FUN_8c0b5794(w, 21.0f, 6.0f);
                }
                w->state = w->state + 1;
            }
        } else if (w->state == 1) {
            if (p->fade != 0) {
                w->state = 2;
            }
        } else if (w->state == 2) {
            task_end(work);
            return;
        }
        w->angle = p->blade_base + w->offset;
    } else {
        task_end(work);
    }
}

/* 8C0B533C: a rotor blade's draw: in the rotor's matrix (+0x90) turned by its angle, its model (0x40005, flags 2) at
   (0, -4, 0) and scaled by the rotor's size (+0xC) */
void rotor_blade_draw(void *work)
{
    RotorBlade *w = work;

    njPushMatrixEx();
    njSetMatrix(0, &w->rotor->matrix);
    njRotateY(0, w->angle);
    njGetMatrix(&w->matrix);
    njTranslate(0, 0.0f, -4.0f, 0.0f);
    njScale(0, 1.0f, 1.0f, w->rotor->size);
    model_draw(2, 0x40005);
    njPopMatrixEx();
}
