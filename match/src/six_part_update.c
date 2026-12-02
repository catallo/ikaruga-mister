/* six_part_update.c: the six-part model's update (six_part_update.h): a state machine of 8 states that brings the model in
   at stage position 16000, spins it up, lets it settle, and ends the task at stage position 750. */
#include "sdk.h"
#include "task.h"
#include "game.h"
#include "script.h"
#include "sound.h"
#include "tween.h"
#include "six_part_update.h"

/* 8C0CCBA0: the model's update. 0: waits for the stage to pass 16000 (sound 0x103); 1: the angle rises (its speed to 32)
   to 0x1000; 2: waits for the stage's section 1 and wait 1, tweens the camera float (to 50 over 200); 3: the body's three
   spins ramp up and down (every 16th, 32nd frame) and turn it, until the stage's wait is 2, then its turns wrap about 0
   (+-0x8000); 4: the turns damped by 0.99; at section 2 the side place is 55 and the camera float tweens again; 5: damped;
   past stage position 25 sound 0x109 and a tween (to 60); 6: damped, the side parts fall (the speed to -0.35) until their
   place is below 0 (sound 0x10A); 7: damped; the task ends at stage position 750 */
void six_part_update(void *work)
{
    SixPartWork *w = work;

    switch (w->state) {
    case 0:
        if (stage_state_q.pos > 16000.0f) {
            snd_midi_play(0, 0x103);
            w->state++;
        }
        break;
    case 1:
        if (w->rise_speed < 0x20) {
            w->rise_speed++;
        }
        if (w->angle < 0x1000) {
            w->angle += w->rise_speed;
        } else {
            w->unk_04 = 0;
            w->angle = 0;
            w->state++;
        }
        break;
    case 2:
        if (stage_state_q.section == 1 && stage_state_q.waits == 1) {
            tween_float_start(50.0f, 0x80, &stage_state_q.flags[18], &stage_state_q.cam_unk_134, 200);
            w->state++;
        }
        break;
    case 3:
        if ((g_frame_run & 15) == 0) {
            if (w->spin[0] < 64) {
                w->spin[0]++;
            }
            if (w->turn_y == 0) {
                if (w->spin[1] < 64) {
                    w->spin[1]++;
                } else {
                    w->turn_y ^= 1;
                }
            } else if (w->spin[1] > -64) {
                w->spin[1]--;
            } else {
                w->turn_y ^= 1;
            }
        }
        if ((g_frame_run & 31) == 0) {
            if (w->turn_z == 0) {
                if (w->spin[2] < 48) {
                    w->spin[2]++;
                } else {
                    w->turn_z ^= 1;
                }
            } else if (w->spin[2] > -48) {
                w->spin[2]--;
            } else {
                w->turn_z ^= 1;
            }
        }
        w->rot[0] += w->spin[0];
        w->rot[1] += w->spin[1];
        w->rot[2] += w->spin[2];
        if (stage_state_q.waits == 2) {
            w->rot[0] &= 0xFFFF;
            w->rot[0] -= 0x8000;
            w->rot[1] &= 0xFFFF;
            w->rot[1] -= 0x8000;
            w->rot[2] &= 0xFFFF;
            w->rot[2] -= 0x8000;
            w->state++;
        }
        break;
    case 4:
        w->rot[0] = (Sint32)((Float)w->rot[0] * 0.99f);
        w->rot[1] = (Sint32)((Float)w->rot[1] * 0.99f);
        w->rot[2] = (Sint32)((Float)w->rot[2] * 0.99f);
        if (stage_state_q.section == 2) {
            w->side_x = 55.0f;
            tween_float_start(50.0f, 0x80, &stage_state_q.flags[18], &stage_state_q.cam_unk_134, 200);
            w->state++;
        }
        break;
    case 5:
        w->rot[0] = (Sint32)((Float)w->rot[0] * 0.99f);
        w->rot[1] = (Sint32)((Float)w->rot[1] * 0.99f);
        w->rot[2] = (Sint32)((Float)w->rot[2] * 0.99f);
        if (stage_state_q.pos > 25.0f) {
            snd_midi_play(0, 0x109);
            tween_float_start(60.0f, 0x80, &stage_state_q.flags[18], &stage_state_q.cam_unk_134, 200);
            w->state++;
        }
        break;
    case 6:
        w->rot[0] = (Sint32)((Float)w->rot[0] * 0.99f);
        w->rot[1] = (Sint32)((Float)w->rot[1] * 0.99f);
        w->rot[2] = (Sint32)((Float)w->rot[2] * 0.99f);
        if (w->fall > -0.35f) {
            w->fall -= 0.005f;
        }
        w->side_x += w->fall;
        if (w->side_x < 0.0f) {
            snd_midi_play(0, 0x10A);
            w->side_x = 0.0f;
            w->state++;
        }
        break;
    case 7:
        w->rot[0] = (Sint32)((Float)w->rot[0] * 0.99f);
        w->rot[1] = (Sint32)((Float)w->rot[1] * 0.99f);
        w->rot[2] = (Sint32)((Float)w->rot[2] * 0.99f);
        if (750.0f <= stage_state_q.pos) {
            task_end(w);
        }
        break;
    }
}
