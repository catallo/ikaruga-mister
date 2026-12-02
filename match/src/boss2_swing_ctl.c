/* boss2_swing_ctl.c: the second boss's swing controller (boss2_swing_ctl_make: a task on list 3, work 0xD8, no draw).
   Its state 0 makes two spiral shots (boss2_shot_make, from its two specs) once no watch slot holds a work; state 1 waits
   for them to end and remakes a shot while its count lasts and the frame is before 0x603; when both are gone it moves
   on. State 2, from frame 70 of each batch, makes eleven swings (boss2_swing_make) across from -35 by 7, the side
   alternating, twice. It ends at frame 0x73B (players_dec_26 first). */
#include "sdk.h"
#include "task.h"
#include "watch.h"
#include "title.h"
#include "boss2_shot.h"
#include "boss2_swing.h"
#include "boss2_swing_ctl.h"

/* 8C0AAC8C: the controller's update */
void boss2_swing_ctl_update(void *work)
{
    Boss2SwingCtl *w = work;

    if (w->frame < 0x73B) {
        if (w->state == 0) {
            if (watch_count(0) == 0) {
                w->shot_a = boss2_shot_make((Sint32 *)w->shot_spec[0], (Sint16)w->frame);
                w->shot_b = boss2_shot_make((Sint32 *)w->shot_spec[1], (Sint16)w->frame);
                w->state = w->state + 1;
            }
        } else if (w->state == 1) {
            if (w->shot_a != 0 && *((Uint8 *)w->shot_a - 0x17) != 0) {
                w->left_a = w->left_a - 1;
                if (w->left_a == 0 || w->frame > 0x603) {
                    w->shot_a = 0;
                } else {
                    w->shot_a = boss2_shot_make((Sint32 *)w->shot_spec[0], (Sint16)w->frame);
                }
            }
            if (w->shot_b != 0 && *((Uint8 *)w->shot_b - 0x17) != 0) {
                w->left_b = w->left_b - 1;
                if (w->left_b == 0 || w->frame > 0x603) {
                    w->shot_b = 0;
                } else {
                    w->shot_b = boss2_shot_make((Sint32 *)w->shot_spec[1], (Sint16)w->frame);
                }
            }
            if (w->left_a + w->left_b == 0) {
                w->count = 0;
                w->batches = 0;
                w->state = w->state + 1;
            }
        } else if (w->state == 2 && w->frame < 0x6D6) {
            Uint8 c = w->count;

            w->count = c + 1;
            if (c == 70) {
                Float x = -35.0f;
                Sint32 i = 0;

                w->swing[0x38] = 0;
                do {
                    *(Float *)&w->swing[0x18] = x;
                    boss2_swing_make((Sint32 *)w->swing);
                    i = i + 1;
                    w->swing[0x38] = w->swing[0x38] ^ 1;
                    x = x + 7.0f;
                } while (i < 11);
                w->batches = w->batches + 1;
                w->count = 0;
            }
        }
        w->frame = w->frame + 1;
    } else {
        players_dec_26();
        task_end(w);
    }
}

/* 8C0AAE58: makes the swing controller (task boss2_swing_ctl_update, list 3, work 0xD8): its swing spec and its two shot
   specs copied from the stage's data, its counts at 2, no shots, state 0 */
void boss2_swing_ctl_make(void)
{
    Boss2SwingCtl *w = task_create(boss2_swing_ctl_update, 0, 0xD8, 3);

    if (w != 0) {
        Uint32 *src = (Uint32 *)0x8C0E8940;
        Uint32 *shots = (Uint32 *)0x8C0E8980;
        Sint32 i;

        w->state = 0;
        w->frame = 0;
        for (i = 0; i < 16; i++) {
            ((Uint32 *)w->swing)[i] = src[i];
        }
        w->left_b = 2;
        w->left_a = 2;
        for (i = 0; i < 32; i++) {
            ((Uint32 *)w->shot_spec)[i] = shots[i];
        }
        w->shot_b = 0;
        w->shot_a = 0;
    }
}
