/* boss_blast.c: a boss's death blast: a task on list 4 (work 0x7C). For 180 frames it makes turning sprites about
   the boss's place (spin_create) while two glows grow; at 113 the screen flashes red, at 152 something goes off
   (8C08E6C4), at 180 the screen goes white. Then the burst: a fade, sparks and rings for 60 frames, and the flash
   fades out; then 90 frames more and it tells the stage one event less (players_dec_26) and ends. */
#include "sdk.h"
#include "task.h"
#include "screen.h"
#include "sound.h"
#include "game.h"
#include "spin_fx.h"
#include "bullet.h"
#include "ring_fx.h"
#include "boss_blast.h"

extern Sint32 DAT_8c175098;                 /* the screen's colour effect (fade_draw's draw_blend argument): 0x1000000 at the red flash */
extern Sint32 rand16(void);                 /* 8C079530 */
extern void FUN_8c094498(void);                            /* 8C094498 */
extern void sparks_burst_q(Sint32 kind, NJS_POINT3 *pos, Sint32 zero, Uint32 colour, Float s0, Float s1, Float s2,
                           Float s3, Sint32 n);            /* 8C08C168 */
extern void players_dec_26(void);           /* 8C08260C */


/* 8C08E998: a blast's update, by its state (0 and 2 go on into 1 and 3) */
void boss_blast_update(void *work)
{
    RingTask *w = work;
    Uint8 i;
    Uint16 t;

    switch (U8(w->phase)) {
    case 0:
        w->alpha_a = 0;
        w->alpha_b = 0;
        w->scale_a = 1.0f;
        w->scale_b = 1.0f;
        w->reach = 17.5f;
        w->timer = 0;
        w->phase++;
        /* fall through */
    case 1:
        w->reach = w->reach + 0.3f;
        for (i = 0; i < 1; i++) {
            Sint32 r = rand16();
            spin_create(3, w->reach * w->size, 0.015f, w->size * 0.05f, w, 0, &w->matrix, 0, r);
        }
        if (w->alpha_a < 255) {
            w->alpha_a += 5;
        }
        if (w->scale_a < 12.0f) {
            w->scale_a = w->scale_a + 0.75f;
        }
        if (w->alpha_b < 0xA0) {
            w->alpha_b += 2;
        }
        if (w->scale_b < 9.0f) {
            w->scale_b = w->scale_b + 0.05f;
        }
        if (w->timer == 0x71) {
            DAT_8c175098 = 0x1000000;
            fade_set(0, 255, 0, 0);
            fade_start(0x32FFC864, 0x32FFC864, 0x32FFC864, 0x32FFC864, 60);
            fade_start(0xC8FFFFFF, 0xC8FFFFFF, 0xC8FFFFFF, 0xC8FFFFFF, 4);
        }
        if (w->timer == 0x98) {
            wave_ring_in(&w->point.x, w->size * 50.0f);
        }
        if (w->timer == 0xB4) {
            fade_stop();
            fade_set(255, 255, 255, 255);
            w->phase++;
        }
        njPushMatrixEx();
        njSetMatrix(0, w->owner_matrix);
        njGetMatrix(&w->matrix);
        njPopMatrixEx();
        w->timer++;
        break;
    case 2:
        FUN_8c094498();
        w->scale_c = 6.0f;
        w->alpha_c = 255;
        w->timer = 0;
        w->ring_phase = 0;
        w->ring = 1.0f;
        fade_start(0x78FF9632, 0x78FF9632, 0x78FF9632, 0x78FF9632, 25);
        fade_start(0, 0, 0, 0, 60);
        wave_ring_out(&w->point.x, w->size * 25.0f);
        snd_midi_play(0, 20);
        w->phase++;
        /* fall through */
    case 3:
        w->scale_c = w->scale_c - 0.025f;
        if (w->timer < 0x3D) {
            sparks_burst_q(4, &w->point, 0x8000, 0xFFFF, w->size * 4.5f, w->size * 0.75f, 0.225f, 0.05f, 16);
            if ((w->timer & 3) == 0) {
                if (w->timer < 30 || (w->timer & 4) == 0) {
                    bullet_ring_a(&w->point, 0, 27, 0.0f, w->ring * w->size, w->size * 0.75f);
                } else {
                    bullet_ring_fade(&w->point, 0, 21, 0.0f, w->ring * w->size, w->size * 0.75f);
                }
                if (w->ring_phase == 0) {
                    if (w->ring < 3.5f) {
                        w->ring = w->ring + 0.5f;
                    } else {
                        w->ring_phase++;
                    }
                } else if (w->ring_phase == 1) {
                    w->ring = w->ring - 0.15f;
                }
            }
        }
        if (w->timer > 60) {
            if (w->alpha_c < 9) {
                w->timer = 0;
                w->phase++;
                return;
            }
            w->alpha_c -= 8;
        }
        w->timer++;
        break;
    case 4:
        t = w->timer;
        w->timer = t + 1;
        if (t > 90) {
            players_dec_26();
            task_end(w);
        }
        break;
    }
}

/* 8C08EE58: makes a blast (task boss_blast_update/8C08E840, work 0x7C, list 4) for a boss's matrix at a size */
void boss_blast_create(void *owner, Float (*matrix)[16], Float scale)
{
    RingTask *w;

    w = task_create(boss_blast_update, ring_task_draw, 0x7C, 4);
    if (w != 0) {
        ((Task *)w - 1)->level = 0x81;
        w->owner = owner;
        w->owner_matrix = matrix;
        w->size = scale;
        w->phase = 0;
    }
}
