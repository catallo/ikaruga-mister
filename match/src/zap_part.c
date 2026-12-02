/* zap_part.c: parts made from a stage's spec (zap_part.h). A spec's bytes 0x39 and 0x3A and its floats 0x18 and 0x1C give
   a part's room; the parts fall as they go (a frame's time added to their speed down). */
#include "sdk.h"
#include "task.h"
#include "body.h"
#include "part.h"
#include "zap_part.h"

#define ZAP_FRAME_TIME (*(Float *)0x8C200DF4)   /* DAT_8c200df4: the frame's time */

extern void FUN_8c0b03d0(void *work);           /* 8C0B03D0: the part's update (its own file) */
extern void FUN_8c0b0330(void *work);           /* 8C0B0330: its draw */
extern Sint32 zap_fade_step(void *work);         /* 8C0B05BC: the fade's step */

/* 8C0B0530: makes a part from spec src (task list 3, work 0x7C, update 8C0B03D0, draw 8C0B0330): set up by part_setup
   (model 10 of the spec's tables), not in the hit list, its speed zero, its extra the spec's pointer at +0x18, and its
   byte 0x6A the spec's byte 0x39 */
void zap_part_make(Sint32 *src)
{
    PartB *p = task_create(FUN_8c0b03d0, FUN_8c0b0330, 0x7C, 3);

    if (p != 0) {
        p->unk_68 = 0;
        part_setup((Uint8 *)p, src, 10, (Sint32)0x8C0EEC14, (Sint32)0x8C0EEC1C);
        *(Uint16 *)((Uint8 *)p + 0x28) = *(Uint16 *)((Uint8 *)p + 0x28) | 2;
        p->p.vel.x = 0.0f;
        p->p.vel.y = 0.0f;
        p->p.vel.z = 0.0f;
        p->extra = *(void **)((Uint8 *)src + 0x18);
        p->unk_6a = *(Uint8 *)((Uint8 *)src + 0x39);
    }
}

/* 8C0B0670: makes a fade part from src (family B, extra 2 bytes, flag 4: its kill is the other sound) with the fade's step
   (zap_fade_step), its speed 0, the frame's time down, and its counter 0 */
void zap_fade_make(Sint32 *src)
{
    PartB *p = part_b_make(src, 2);

    if (p != 0) {
        p->step = zap_fade_step;
        p->flags = p->flags | 4;
        p->p.vel.x = 0.0f;
        p->p.vel.y = ZAP_FRAME_TIME;
        p->p.vel.z = 0.0f;
        *(Uint16 *)p->extra = 0;
    }
}

/* 8C0B06C8: a sway part's step. While its count is 0 (its sway): if the part was drawn out of view (culled), it ends (1).
   Else its place sways: its angle goes on by its speed (up to 0x200, from 0x20 a frame) while it is under 0x8000, and
   its x is amp * cos(angle) + base; its x speed is the change in x, and its y speed grows by 0.0175 a frame. Its y then
   goes on by its y speed. Each frame the count, if not 0, goes down by one */
Sint32 zap_sway_step(void *work)
{
    PartB *w = work;
    SwayFx *f = w->extra;

    if (f->count == 0) {
        if (w->p.culled != 0) {
            return 1;
        }
        w->p.vel.x = w->p.pos.x;
        if (f->angle < 0x8000) {
            if (f->speed < 0x200) {
                f->speed = f->speed + 0x20;
            }
            f->angle = f->angle + f->speed;
            w->p.pos.x = f->amp * njCos(f->angle) + f->base;
        }
        w->p.vel.x = w->p.pos.x - w->p.vel.x;
        w->p.vel.y = w->p.vel.y + 0.0175f;
    }
    w->p.pos.y = w->p.pos.y + w->p.vel.y;
    if (f->count != 0) {
        f->count = f->count - 1;
    }
    return 0;
}

/* 8C0B0780: makes a sway part from src (family B, extra 20 bytes): its step zap_sway_step, its speed zero, the frame's
   time down, and its extra: the count (spec bytes 0x39 and 0x3A, high then low), the amp (spec 0x18) and the centre
   (spec 0x1C); its angle and speed zero */
void zap_sway_make(Sint32 *src)
{
    PartB *p = part_b_make(src, 20);

    if (p != 0) {
        SwayFx *f;
        Uint8 *b = (Uint8 *)src;

        p->step = zap_sway_step;
        p->p.vel.x = 0.0f;
        p->p.vel.y = ZAP_FRAME_TIME;
        p->p.vel.z = 0.0f;
        f = p->extra;
        f->speed = 0;
        f->angle = 0;
        f->count = (Uint16)((b[0x39] << 8) | b[0x3A]);
        f->amp = *(Float *)(b + 0x18);
        f->base = *(Float *)(b + 0x1C);
    }
}
