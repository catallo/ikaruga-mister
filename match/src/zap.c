/* zap.c: a zap, the bolt of light that runs up the field (zap.h). zap_make takes its spec (the place, the kind, the mode
   and the numbers of the lerps) and makes five sparks (zap_spark.c). Each frame zap_update runs its mode's state
   routine, moves it up by the frame's time and turns its motion; it ends when it has gone below -40. */
#include "sdk.h"
#include "task.h"
#include "sound.h"
#include "motion.h"
#include "zap.h"
#include "zap_spark.h"

#define ZAP_FRAME_TIME (*(Float *)0x8C200DF4)   /* DAT_8c200df4: the frame's time */

/* 8C0B0A28: a zap's state routine, mode 1. State 0 waits until the zap is below key; then it plays its start sound (if
   snd_b), its speed is 8, and its place lerps from where it is to to1 over step1 a frame. State 1 counts t up by half
   its step a frame: at t 0x2000 the music fades (once), at 0x3C00 a shot sound plays (once); up to 0x4000 the place
   is an ease (sin) between the lerp's two ends, then it is at the end and state 2 begins. State 2 eases the speed to 0. */
void zap_step_1(Zap *z)
{
    Float s, k, m;

    if (z->state == 0) {
        if (z->pos.y < z->key) {
            if (z->snd_b != 0) {
                snd_midi_play(0, 0x100);
            }
            z->speed = 8.0f;
            z->t = 0;
            z->from = z->pos.x;
            z->to = z->to1;
            z->step = (Sint32)z->step1;
            z->state = z->state + 1;
        }
    } else if (z->state == 1) {
        z->t = z->t + (z->step >> 1);
        if (z->snd_c != 0 && z->t >= 0x2000) {
            snd_midi_vol(4, -127, 0x1000);
            z->snd_c = 0;
        }
        if (z->snd_a != 0 && z->t >= 0x3C00) {
            snd_shot_play(&z->pos, 0x101);
            z->snd_a = 0;
        }
        if (z->t < 0x4000) {
            s = (Float)njSin(z->t);
            k = 1.0f - s;
            m = 1.0f - k;
            z->pos.x = z->from * k + z->to * m;
        } else {
            z->pos.x = z->to;
            z->state = z->state + 1;
        }
    } else if (z->state == 2) {
        if (z->speed > 0.0f) {
            z->speed = z->speed - 0.125f;
        }
    }
}

/* 8C0B0B68: a zap's state routine, mode 2. State 0 waits as mode 1's does, then lerps to to1 over step1 (no speed).
   State 1 runs the lerp with a cosine ease (k = cos * 0.5 + 0.5 of t), and at t 0x8000 starts the lerp back to to2 over
   step2. State 2 is the same ease, and ends at t 0x8000 with the place at its end. */
void zap_step_2(Zap *z)
{
    Float k;

    if (z->state == 0) {
        if (z->pos.y < z->key) {
            z->t = 0;
            z->from = z->pos.x;
            z->to = z->to1;
            z->step = (Sint32)z->step1;
            z->state = z->state + 1;
        }
    } else if (z->state == 1) {
        z->t = z->t + z->step;
        if (z->t < 0x8000) {
            k = (Float)njCos(z->t) * 0.5f + 0.5f;
            z->pos.x = z->from * k + z->to * (1.0f - k);
        } else {
            z->pos.x = z->to;
            z->from = z->pos.x;
            z->to = z->to2;
            z->step = (Sint32)z->step2;
            z->t = 0;
            z->state = z->state + 1;
        }
    } else if (z->state == 2) {
        z->t = z->t + z->step;
        if (z->t < 0x8000) {
            k = (Float)njCos(z->t) * 0.5f + 0.5f;
            z->pos.x = z->from * k + z->to * (1.0f - k);
        } else {
            z->pos.x = z->to;
            z->state = z->state + 1;
        }
    }
}

/* 8C0B0C94: a zap's state routine, mode 3. State 0 starts its count at key, its lerp from where it is to to1 over
   step1. Every frame (state 0 and 1) the count goes up by the step, wrapping past 0x8000, and the place is a sine
   ease between the lerp's ends. */
void zap_step_3(Zap *z)
{
    Float s;

    if (z->state == 0) {
        z->t = (Sint32)z->key;
        z->from = z->pos.x;
        z->to = z->to1;
        z->step = (Sint32)z->step1;
        z->state = z->state + 1;
    } else if (z->state != 1) {
        return;
    }
    z->t = z->t + z->step;
    if (z->t > 0x8000) {
        z->t = z->t - 0x8000;
    }
    s = (Float)njSin(z->t);
    z->pos.x = z->from * s + z->to * (1.0f - s);
}

/* 8C0B0D24: the zap's update (list 1, work 0x4C): it ends when it has gone below -40. Else its mode's routine runs, it
   goes up by the frame's time, and its motion steps by its speed */
void zap_update(void *work)
{
    Zap *z = work;

    if (z->pos.y < -40.0f) {
        task_end(z);
    } else {
        switch (z->mode) {
        case 1:
            zap_step_1(z);
            break;
        case 2:
            zap_step_2(z);
            break;
        case 3:
            zap_step_3(z);
            break;
        }
        z->pos.y = z->pos.y + ZAP_FRAME_TIME;
        motion_step(1, 0x90009, 0, &z->frame, z->speed);
    }
}

/* 8C0B0DC0: makes a zap (task list 1, work 0x4C) from spec: its place (x, y, z at 0, 4, 8), its numbers (+0x18 on), its
   kind, mode and sound flags (bytes at 0x39 to 0x3D); its state 0 and its lerp start at 0. Then five sparks (zap_spark_make)
   from it, across at -4 (kind 0) or 4 (kind 1), each one's offset going on by -8 or 8 */
void zap_make(Float *spec)
{
    Zap *z = task_create(zap_update, 0, 0x4C, 1);

    if (z != 0) {
        Float off, step;
        Sint32 i;
        Uint8 *b = (Uint8 *)spec;

        z->state = 0;
        z->speed = 0.0f;
        z->frame = 0.0f;
        z->pos.x = spec[0];
        z->pos.y = spec[1];
        z->pos.z = spec[2];
        z->key = spec[6];
        z->to1 = spec[7];
        z->step1 = spec[8];
        z->to2 = spec[9];
        z->step2 = spec[10];
        z->unk_1c = spec[11];
        z->unk_20 = spec[12];
        z->unk_24 = spec[13];
        z->kind = b[0x39];
        z->mode = b[0x3A];
        z->snd_a = b[0x3B];
        z->snd_b = b[0x3C];
        z->snd_c = b[0x3D];
        if (z->kind == 0) {
            off = -4.0f;
            step = -8.0f;
        } else if (z->kind == 1) {
            off = 4.0f;
            step = 8.0f;
        }
        for (i = 0; i < 5; i++) {
            zap_spark_make(z, off);
            off = off + step;
        }
    }
}
