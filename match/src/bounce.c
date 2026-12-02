/* bounce.c: the bouncing parts (8C0A790C) and their controller task (8C0A79B8, started by 8C0A7B18). A part is a
   part_b (its step 8C0A7810, outside this file) at height 30, on the side's x, moving across at 0.25. */
#include "sdk.h"
#include "task.h"
#include "part.h"
#include "bounce.h"

extern Sint32 FUN_8c0a7810(void *work);        /* 8C0A7810: a bouncing part's step (its place, the bounce at +-22.5) */
extern void FUN_8c0a76dc(void *wave);          /* 8C0A76DC: the controller's wave step, on its work at +0x10 */
extern Sint32 rand16(void);                    /* 8C079530 */
extern void *FUN_8c0a6df8(void *parent, Sint32 extra);     /* 8C0A6DF8: a piece's task (update 8C0A6CA4, draw 8C0A6BF8) */
extern void flak_make(void *owner, Uint32 kind, Uint8 flag, Uint16 mask);   /* 8C0A6B54: a flak of a kind */
extern void spin_piece_update(void);                /* 8C0A7B9C: a spinning piece's update (not named here) */

/* 8C0A790C: makes a bouncing part at height 30, x = +-(|along| + 5) (the side's sign: side 0 is the negative
   one), its x speed 0.25 (-0.25 for side 1), its step FUN_8c0a7810; flag is the part's init byte at +0x38 */
void bounce_part_make(Sint32 side, Uint8 flag, Float along)
{
    Float init[16];                 /* 0x40 bytes: the frame of the game's 0x40 */
    Float x;
    PartB *p;

    x = along;
    if (x <= 0.0f) {
        x = -x;
    }
    x = (x - 17.5f) + 22.5f;
    if (side == 0) {
        x = -x;
    }
    init[0] = x;
    init[1] = 30.0f;
    init[2] = 0.0f;
    init[3] = 0.0f;
    init[4] = 0.0f;
    init[5] = 0.0f;
    ((Uint8 *)init)[0x38] = flag;
    p = part_b_make((Sint32 *)init, 0);
    if (p != 0) {
        p->step = (Sint32 (*)(void *))FUN_8c0a7810;
        p->p.vel.x = side != 0 ? -0.25f : 0.25f;
        p->p.vel.y = 0.0f;
        p->p.vel.z = 0.0f;
    }
}

/* 8C0A79B8: the controller's update: state 0 waits for its height to be -46 or less, then state 1 runs: each 128
   frames (count) a set of parts is made (the side's pair, then the other side's three), its phase goes up, and it
   ends after nine; the height moves by vy every frame */
void bounce_task_update(void *work)
{
    BounceTask *b = work;

    if (b->state == 0) {
        if (b->y <= -46.0f) {
            b->state++;
        }
    } else if (b->state == 1) {
        if ((b->count++ & 0x7F) == 0) {
            switch (b->phase & 3) {
            case 0:
                b->unk_48 = 0;
                break;
            case 1:
            case 3:
                b->unk_48 = 2;
                break;
            case 2:
                b->unk_48 = 1;
                break;
            }
            FUN_8c0a76dc(b->wave);
            if ((b->phase & 1) != 0) {
                b->side = rand16() & 1;
                bounce_part_make(b->side, b->phase & 2, *(Float *)&b->wave[1] - 15.0f);
                bounce_part_make(b->side, b->phase & 2, *(Float *)&b->wave[1] - 5.0f);
                b->side ^= 1;
                bounce_part_make(b->side, (b->phase & 2) ^ 2, *(Float *)&b->wave[1] - 5.0f);
                bounce_part_make(b->side, (b->phase & 2) ^ 2, *(Float *)&b->wave[1] + 5.0f);
                bounce_part_make(b->side, (b->phase & 2) ^ 2, *(Float *)&b->wave[1] + 15.0f);
            }
            b->phase++;
            if (b->phase == 9) {
                task_end(b);
            }
        }
    }
    b->y = b->y + b->vy;
}

/* 8C0A7B18: starts the controller (update bounce_task_update, no draw, work 0x50, list 3): its height from the
   caller's +0x18 (its speed), the wave's span 75 and its other fields as at the start */
void bounce_task_start(Float *src)
{
    BounceTask *b;

    b = task_create(bounce_task_update, 0, 0x50, 3);
    if (b != 0) {
        b->state = 0;
        b->phase = 0;
        b->count = 0;
        b->y = 0.0f;
        b->vy = src[6];
        b->wave[0] = 0;
        *(Float *)&b->wave[1] = 75.0f;
        b->wave[2] = 0;
        b->wave[3] = 0;
        b->wave[4] = 0x8000;
        b->wave[5] = 0;
        b->wave[6] = 0;
        *(Float *)&b->wave[7] = -0.1f;
        b->wave[8] = 0;
        b->unk_48 = 0;
    }
}

/* 8C0A7BD0: makes a spinning piece (a 6DF8 task, update 8C0A7B9C) from the spec: its speed (+0x18, +0x1C, +0x20); its
   spin (+0x3A << 4, negated when +0x3B is set) in its extra room (the pointer at +0xF0); and its flak by the spec's kind
   (+0x39): kind 0 carries flak 1, 4, 7 and 10 on the spec's side (bit 0 of +0x38); kind 1 carries 1 and 10 on that side
   and 4 and 7 on the other. Each flak has mask 7. Returns the piece, or 0 when there is no room */
void *spin_piece_make(void *spec)
{
    Uint8 *s = spec;
    Uint8 *p = FUN_8c0a6df8(spec, 0);
    Sint32 *spin;
    Uint8 side;

    if (p != 0) {
        *(void **)(p + 0xAC) = (void *)spin_piece_update;
        *(Float *)(p + 0x10) = *(Float *)(s + 0x18);
        *(Float *)(p + 0x14) = *(Float *)(s + 0x1C);
        *(Float *)(p + 0x18) = *(Float *)(s + 0x20);
        spin = *(Sint32 **)(p + 0xF0);
        *spin = (Sint32)(s[0x3A] << 4);
        if (s[0x3B] != 0) {
            *spin = -*spin;
        }
        side = s[0x38] & 1;
        if (s[0x39] == 0) {
            flak_make(p, 1, side, 7);
            flak_make(p, 4, side, 7);
            flak_make(p, 7, side, 7);
            flak_make(p, 10, side, 7);
        } else if (s[0x39] == 1) {
            flak_make(p, 1, side, 7);
            flak_make(p, 4, side ^ 1, 7);
            flak_make(p, 7, side ^ 1, 7);
            flak_make(p, 10, side, 7);
        }
    }
    return p;
}
