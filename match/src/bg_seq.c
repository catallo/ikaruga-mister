/* bg_seq.c: the background sequence: a task (list 0, work 0x20) that runs the stage's scripted background by the
   stage position: its state moves on at 2300, 2700 ..., the view's turns are tweened, the sweep bar is made, and
   the strips of its two models scroll each frame. Its draw is two models at the camera's place. */
#include "sdk.h"
#include "task.h"
#include "camera.h"
#include "model.h"
#include "tween.h"
#include "title.h"
#include "sweep_bar.h"
#include "bg_seq.h"

extern Float stage_pos;                                /* 8C1E7D64: the stage's position */
extern Uint8 DAT_8c1e7d59[];                           /* 8C1E7D59: a byte the tweens lock */
extern Sint32 DAT_8c1e7e54;                            /* 8C1E7E54: the value the state 2 tweens */
extern Uint8 *DAT_8c1e3d6c;                            /* 8C1E3D6C: a pointer to a model's bank (cnk_strips_open) */
extern void FUN_8c09dc38(void);                        /* 8C09DC38: the fade task's make (not named) */
extern void FUN_8c09d4f4(void);                        /* 8C09D4F4: makes the task after the sequence (not named) */

/* 8C09D954: the background sequence's update. By state: 0 waits for 2300; 1 waits for 2700 and tweens rot_x to 0 over
   300 frames; 2 waits 900 frames, then tweens rot_y and the fade value; 3 waits 800 frames (the fade task is made at
   480); 4 waits 54 frames, then makes the sweep bar and players_dec_26; 5 ends. From state 3, while x is below -1500
   it creeps on 1 a frame. Each frame both strip sets scroll. */
void bg_seq_update(void *work)
{
    BgSeq *b = work;
    Uint16 old;

    switch (b->state) {
    case 0:
        if (stage_pos > 2300.0f) {
            b->state = b->state + 1;
        }
        break;
    case 1:
        if (stage_pos > 2700.0f) {
            tween_int_start(0, 0, &b->rot_x, 0, 300);
            b->timer = 0;
            b->state = b->state + 1;
        }
        break;
    case 2:
        old = b->timer;
        b->timer = old + 1;
        if (old > 900) {
            tween_int_start(0x80, DAT_8c1e7d59, &DAT_8c1e7e54, -17000, 325);
            tween_int_start(0x80, DAT_8c1e7d59, &DAT_8c1e7e54, 7000, 375);
            tween_int_start(0x80, DAT_8c1e7d59, &DAT_8c1e7e54, 0, 200);
            b->state = b->state + 1;
            b->timer = 0;
        }
        break;
    case 3:
        if (b->timer == 480) {
            FUN_8c09dc38();
        }
        old = b->timer;
        b->timer = old + 1;
        if (old > 800) {
            b->state = b->state + 1;
            b->timer = 0;
        }
        break;
    case 4:
        old = b->timer;
        b->timer = old + 1;
        if (old > 54) {
            sweep_bar_create();
            players_dec_26();
            b->state = b->state + 1;
        }
        break;
    case 5:
        task_end(b);
        return;
    }
    if (b->state > 2) {
        if (b->x < -1500.0f) {
            b->x = b->x + 1.0f;
        }
    }
    cnk_strips_scroll(b->strips_a, 0, 1);
    cnk_strips_scroll(b->strips_b, 0, b->speed);
}

/* 8C09D8C0: the background sequence's draw: its two models at the camera's place (its x added to the height), turned
   about Y then X by its angles */
void bg_seq_draw(void *work)
{
    BgSeq *b = work;

    njPushMatrixEx();
    njTranslate(0, DAT_8c1e7e90->pos[0], DAT_8c1e7e90->pos[1] + b->x, DAT_8c1e7e90->pos[2]);
    njRotateY(0, b->rot_y);
    njRotateX(0, b->rot_x);
    model_draw(0x40000000, 0x40001);
    model_draw(0x40000000, 0x40002);
    njPopMatrixEx();
}

/* 8C09DB4C: the background sequence's end: frees its two strip sets */
void bg_seq_end(void *work)
{
    BgSeq *b = work;

    cnk_strips_close(b->strips_a);
    cnk_strips_close(b->strips_b);
}

/* 8C09DB68: makes the background sequence (task bg_seq_update, draw bg_seq_draw, work 0x20, list 0): state 0, speed
   2, 1.0, place -2000, turns -6144 and 0, the strips of the bank's models at +0x1C and +0x30) */
void bg_seq_create(void)
{
    BgSeq *b;

    b = task_create(bg_seq_update, bg_seq_draw, 0x20, 0);
    if (b != 0) {
        b->state = 0;
        b->speed = 2;
        b->unk_04 = 1.0f;
        b->strips_a = cnk_strips_open((NJS_CNK_OBJECT *)*(Uint32 *)(DAT_8c1e3d6c + 0x1c));
        b->strips_b = cnk_strips_open((NJS_CNK_OBJECT *)*(Uint32 *)(DAT_8c1e3d6c + 0x30));
        ((Task *)b - 1)->end = bg_seq_end;
        b->rot_y = 0;
        b->rot_x = -6144;
        b->x = -2000.0f;
    }
}

/* 8C09DCB4: makes the background sequence and the task after it (FUN_8c09d4f4) */
void bg_seq_start(void)
{
    bg_seq_create();
    FUN_8c09d4f4();
}
