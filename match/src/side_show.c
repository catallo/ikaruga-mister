/* side_show.c: the show a boss side puts on (side_show.h). Its task counts frames in each of 8 states: state 0 sends
   zaps out in a ladder, state 1 four phases of falling parts and zap pairs, 2 drops and zaps, 3 sets up, 4 zap pairs with
   falling parts that turn at random, 5 waits, 6 four zap pairs with rows of falling parts, 7 makes a row of sways and
   ends. */
#include "sdk.h"
#include "task.h"
#include "zap.h"
#include "zap_pair.h"
#include "zap_part.h"
#include "swing.h"
#include "falling_b.h"
#include "fall_part.h"
#include "drop_part.h"
#include "side_show.h"

extern Uint32 rand16(void);                     /* 8C079530 */
extern Float rand_f(void);                      /* 8C07954C: -1 to 1 */
extern Uint8 DAT_8c174e18;                      /* 8C174E18: the stage setting (0 to 2) */
extern Float DAT_8c200df4;                      /* 8C200DF4: the frame's time */

/* a spec the callees read: 14 words (floats or integers), then bytes from 0x38 */
typedef union {
    Float f;
    Sint32 i;
} Word;

typedef struct Rec {
    Word w[14];
    Uint8 b[8];
} Rec;

/* 8C0B10E4: a boss side's show */
void side_show_update(SideShow *w)
{
    switch (w->state) {
    case 0:
        if (w->t >= 0x40 && w->t <= 0xd0 && (w->t & 0xf) == 0) {
            Rec r;

            r.w[0].f = 0.0f;
            r.w[1].f = 50.0f;
            r.w[2].f = 0.0f;
            r.w[6].f = (Float)(60 - (((Sint32)w->t - 0x40) >> 4) * 5);
            r.w[7].f = -25.0f;
            r.w[8].f = (Float)(0x8000 / (150 - ((0xd0 - (Sint32)w->t) >> 4) * 8));
            r.w[9].f = 0.0f;
            r.w[10].f = 0.0f;
            r.w[11].f = 0.0f;
            r.w[12].f = 0.0f;
            r.w[13].f = 0.0f;
            r.b[1] = 0;
            r.b[2] = 1;
            r.b[3] = 1;
            r.b[4] = (w->t == 0x40);
            r.b[5] = (w->t == 0xd0);
            zap_make(&r.w[0].f);
            r.w[7].f = 25.0f;
            r.b[1] = 1;
            r.b[3] = 0;
            r.b[4] = 0;
            r.b[5] = 0;
            zap_make(&r.w[0].f);
        }
        if (w->t > 0x140) {
            w->t = 0;
            w->timer = 0;
            w->phase = 0;
            w->span = 128.0f;
            w->scroll = 0.0f;
            w->state = w->state + 1;
        }
        break;
    case 1:
        if ((w->timer & 3) == 0 && w->count < 12) {
            Rec r;

            r.w[0].f = w->pos + (w->flip ? 2.5f : -2.5f);
            r.w[1].f = 70.0f;
            r.w[2].f = 0.0f;
            r.w[3].i = 0;
            r.w[4].i = 0x8000;
            r.w[5].i = 0;
            if (DAT_8c174e18 == 2) {
                if (w->phase == 0) {
                    r.b[0] = 0;
                } else if (w->phase == 1) {
                    r.b[0] = 1;
                } else if (w->phase == 2) {
                    if (w->count < 6) {
                        r.b[0] = 1 - ((w->count & 1) == 0);
                    } else {
                        r.b[0] = ((w->count & 1) == 0);
                    }
                } else if (w->phase == 3) {
                    if (w->count < 6) {
                        r.b[0] = ((w->count & 1) == 0);
                    } else {
                        r.b[0] = 1 - ((w->count & 1) == 0);
                    }
                }
            } else if (w->phase == 0) {
                if (w->count < 6) {
                    r.b[0] = 1 - ((w->count & 1) == 0);
                } else {
                    r.b[0] = ((w->count & 1) == 0);
                }
            } else if (w->phase == 1) {
                if (w->count < 6) {
                    r.b[0] = ((w->count & 1) == 0);
                } else {
                    r.b[0] = 1 - ((w->count & 1) == 0);
                }
            } else {
                r.b[0] = ((Sint32)w->count % 6 > 2);
                if (w->phase & 1) {
                    r.b[0] = r.b[0] ^ 1;
                }
            }
            fall_make(&r.w[0].i);
            w->flip = w->flip ^ 1;
            w->count = w->count + 1;
        }
        w->timer = w->timer + 1;
        if ((w->t & 0x7f) == 0x7f) {
            w->timer = 0;
            w->count = 0;
            w->phase = w->phase + 1;
        }
        if ((w->t & 0xf) == 0) {
            Float dx;

            if ((w->t & 0x7f) > 0x4f) {
                Rec r;

                r.w[0].f = w->pos;
                r.w[1].f = 58.0f;
                r.w[2].f = 0.0f;
                r.w[3].i = 0;
                r.w[4].i = 0;
                r.w[5].i = 0;
                r.w[6].f = (Float)((3 - w->phase) * 5 + 34);
                r.w[7].f = 0.3f - (Float)(3 - w->phase) * 0.05f;
                r.b[0] = 0;
                r.b[1] = w->dir;
                falling_b_make(&r.w[0].f);
                if ((w->t & 0x7f) == 0x50) {
                    dx = 8.0f;
                } else {
                    dx = 5.0f;
                }
            } else {
                dx = 8.0f;
            }
            if (DAT_8c174e18 == 0) {
                dx += 1.5f;
            }
            zap_pair_make(dx, (Float *)w, (w->t & 0x7f) != 0x50, w->n == 0, w->phase == 4);
            if (w->span > 0.0f) {
                w->span -= 4.0f;
            }
            if ((w->t & 0x7f) > 0x4f) {
                swing_step((Swing *)w);
            } else if ((rand16() & 7) == 0) {
                w->dir = w->dir ^ 1;
            }
            w->n = w->n + 1;
        }
        if (w->phase == 4) {
            w->pos = 0.0f;
            w->span = 100.0f;
            w->t = 0;
            w->state = w->state + 1;
        }
        break;
    case 2:
        if (w->t >= 0x40 && w->t < 0xe0 && (w->t & 0xf) == 0) {
            Rec r;

            r.w[0].f = (Float)((w->t & 0x10) ? 4 : -4);
            r.w[1].f = 40.0f;
            r.w[2].f = 0.0f;
            r.w[3].i = 0;
            r.w[4].i = 0x8000;
            r.w[5].i = 0;
            r.b[0] = 0;
            r.w[6].f = 0.0f;
            r.w[7].f = -0.5f;
            r.w[8].f = 0.0f;
            drop_make(&r.w[0].i, -1.25f, -0.05f, 0);
            r.w[0].f = -r.w[0].f;
            r.b[0] = r.b[0] ^ 1;
            drop_make(&r.w[0].i, -1.25f, -0.05f, 0);
        }
        if (w->t >= 0x40 && w->t < 0xd1 && (w->t & 0xf) == 0) {
            zap_pair_make(0.0f, (Float *)w, 1, w->t == 0x40, w->t == 0xd0);
            w->span -= 5.0f;
        }
        if (w->t > 0x140) {
            w->pos = 0.0f;
            w->t = 0;
            w->state = w->state + 1;
        }
        break;
    case 3:
        w->span = 90.0f;
        w->t = 0;
        w->speed = 40.0f;
        w->drift = 0.35f;
        w->dx = 5.75f;
        if (DAT_8c174e18 == 0) {
            w->dx += 1.5f;
        }
        w->dir_b = w->dir;
        w->turn = 0;
        w->n = 0;
        w->state = w->state + 1;
        break;
    case 4:
        if ((w->t & 0xf) == 0) {
            Rec r;
            Float tab[5] = { -1.0f, 0.75f, 0.25f, -0.25f, -1.0f };

            zap_pair_make(w->dx, (Float *)w, 1, w->n == 0, w->count == 20);
            r.w[0].f = w->pos;
            r.w[1].f = 50.0f;
            r.w[2].f = 0.0f;
            r.w[3].i = 0;
            r.w[4].i = 0;
            r.w[5].i = 0;
            r.w[6].f = w->speed;
            r.w[7].f = 0.0f;
            r.b[0] = ((Sint32)w->n % 6 >= 3);
            r.b[1] = w->dir;
            falling_b_make(&r.w[0].f);
            w->turn = w->turn + 1;
            if (tab[w->turn] < rand_f()) {
                w->dir = w->dir ^ 1;
                w->turn = 0;
            }
            swing_step((Swing *)w);
            if (w->span > 0.0f) {
                w->span -= 4.0f;
            }
            w->n = w->n + 1;
        }
        if (w->n > 20) {
            w->t = 0;
            w->state = w->state + 1;
        }
        break;
    case 5:
        if (w->t > 0x6e) {
            w->n = 0;
            w->pos = 0.0f;
            w->span = 30.0f;
            w->state = w->state + 1;
        }
        break;
    case 6:
        if ((w->t & 0xf) == 0) {
            zap_pair_make(0.0f, (Float *)w, 1, w->n == 0, w->n == 3);
            w->n = w->n + 1;
            if (w->n < 4) {
                Rec r;

                r.w[0].f = 18.5f;
                r.w[1].f = 58.0f;
                r.w[2].f = 0.0f;
                r.w[3].i = 0;
                r.w[4].i = 0;
                r.w[5].i = 0;
                r.w[6].f = 40.0f;
                r.w[7].f = 0.075f;
                r.b[0] = 0;
                r.b[1] = 1;
                falling_b_make(&r.w[0].f);
                r.w[0].f = 12.5f;
                falling_b_make(&r.w[0].f);
                r.w[0].f = -18.5f;
                r.b[1] = 0;
                falling_b_make(&r.w[0].f);
                r.w[0].f = -12.5f;
                falling_b_make(&r.w[0].f);
            }
        }
        if (w->n >= 4) {
            w->state = w->state + 1;
            w->t = 0;
        }
        break;
    case 7:
        if (w->t == 60) {
            Rec s;
            Uint8 i = 0;
            Sint32 k = 15;

            s.w[1].f = 40.0f;
            s.w[2].f = 0.0f;
            s.w[3].i = 0;
            s.w[4].i = 0;
            s.w[5].i = 0;
            s.b[0] = 0;
            do {
                s.b[1] = (Uint16)k >> 8;
                s.b[2] = k;
                if ((i & 1) == 0) {
                    s.w[6].f = -18.5f;
                    s.w[7].f = 2.0f;
                } else {
                    s.w[6].f = 18.5f;
                    s.w[7].f = -2.0f;
                }
                s.w[0].f = s.w[6].f + s.w[7].f;
                zap_sway_make(&s.w[0].i);
                s.w[1].f += 10.0f;
                i++;
                k += 10;
            } while (i < 6);
            task_end(w);
            return;
        }
        break;
    }
    w->t = w->t + 1;
    w->scroll -= DAT_8c200df4;
}
