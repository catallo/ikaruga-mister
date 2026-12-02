/* tm_page3.c: the test program's bookkeeping page, and the two directions the text drawer turns a line by (tm_page3.h) */
#include "sdk.h"
#include "tm_pages_a.h"
#include "tm_pages_b.h"
#include "tm_page3.h"

extern Uint32 __l_divu(Uint32 a, Uint32 b);     /* 8C04D3F8: the compiler's unsigned divide */

/* the data the bookkeeping page reads: tm_probe_buf (the backup's buffer, 0x3C84 bytes) holds the games' figures */
typedef struct {
    Uint8 unk_000[0x3C1C];
    Sint32 games;           /* +0x3C1C: the number of games, -1 when there is none */
    Uint32 secs_a;          /* +0x3C20: a time in seconds, shown as days, hours, minutes, seconds */
    Uint32 secs_b;          /* +0x3C24: a time in seconds, shown as hours, minutes, seconds */
    Sint32 secs_sum;        /* +0x3C28: the sum of the games' times in seconds (-1: none); its mean is shown */
    Sint32 secs_c;          /* +0x3C2C: a time in seconds (-1: none) */
    Sint32 hist[21];        /* +0x3C30: the games in each minute of play, 0 to 19 minutes, and 20 and over; -1: none */
} TmBookData;

/* 8C04E860: the bookkeeping page (the page routines' table, with the page state): the first page (step 0) shows the
   number of games, a time, the mean time and two more times; the second (step 1) a histogram of the games by
   minute of play. The step goes up each time flags_b[2] (a key) is set; after the second step the page goes back to
   the menu's first page. Returns 0. */
Sint32 tm_bookkeeping(TmPageState *ps)
{
    TmBookState *st = (TmBookState *)ps;
    TmBookData *bk = (TmBookData *)tm_probe_buf;
    Sint32 i;

    tm_text_printf(8.0f, 6.0f, tm_msgs + 0x193, st->step + 1);
    if (st->step == 0) {
        tm_text_printf(2.0f, 8.0f, tm_msgs + 0x1a4);
        if (bk->games == -1) {
            tm_text_printf(21.0f, 8.0f, tm_msgs);
        } else {
            tm_text_printf(19.0f, 8.0f, tm_msgs + 0x1b4, bk->games);
        }
        tm_text_printf(2.0f, 10.0f, tm_msgs + 0x1b9);
        tm_time_dhms(14, 10, bk->secs_a);
        tm_text_printf(2.0f, 12.0f, tm_msgs + 0x1c3);
        if (bk->games == 0) {
            tm_time_hms(20, 12, 0);
        } else if (bk->secs_sum == -1 || bk->games == -1) {
            tm_text_printf(21.0f, 12.0f, tm_msgs);
        } else {
            tm_time_hms(20, 12, __l_divu(bk->secs_sum, bk->games));
        }
        tm_text_printf(2.0f, 14.0f, tm_msgs + 0x1d5);
        tm_time_hms(20, 14, bk->secs_b);
        tm_text_printf(2.0f, 16.0f, tm_msgs + 0x1e7);
        if (bk->secs_c == -1) {
            tm_time_hms(20, 16, 0);
        } else {
            tm_time_hms(20, 16, bk->secs_c);
        }
        tm_text_printf(1.0f, 34.0f, tm_msgs + 0x1fa);
    } else {
        tm_text_printf(8.0f, 9.0f, tm_msgs + 0x218);
        for (i = 0; i < 21; i++) {
            if (i == 20) {
                tm_text_printf(3.0f, (Float)(i + 11), tm_msgs + 0x227);
                tm_time_ms(10, i + 11, i * 60);
            } else {
                tm_time_ms(3, i + 11, i * 60);
                tm_text_printf(9.0f, (Float)(i + 11), tm_msgs + 0x22c);
                tm_time_ms(10, i + 11, (i + 1) * 60 - 1);
            }
            if (bk->hist[i] == -1) {
                tm_text_printf(19.0f, (Float)(i + 11), tm_msgs);
            } else {
                tm_text_printf(17.0f, (Float)(i + 11), tm_msgs + 0x1b4, bk->hist[i]);
            }
        }
        tm_text_printf(3.0f, 34.0f, tm_msgs + 0x22e);
    }
    if (tm_flags_b[2] != 0) {
        st->step++;
        if (st->step == 2) {
            st->page = 0;
        }
    }
    return 0;
}

/* 8C04F14C: the two directions of a text line at an angle, a quarter turn on from the angle of tm_dirs_angle: a
   character's width goes along a (16 dots, at the angle plus a quarter turn), the line's height along b (16 dots,
   turned a further quarter). Angle 0 gives a = (0, 16) and b = (-16, 0) without calling the sine and cosine. The
   position is not used. */
void tm_dirs_angle_plus90(NJS_POINT3 *pos, Sint32 angle, Float *a, Float *b)
{
    Float s;
    Float c;

    if (angle == 0) {
        a[0] = 0.0f;
        a[1] = 16.0f;
        b[0] = -16.0f;
        b[1] = 0.0f;
        return;
    }
    angle = angle + 0x4000;
    s = njSin(angle);
    c = njCos(angle);
    a[0] = c * 16.0f;
    a[1] = s * 16.0f;
    b[0] = s * -16.0f;
    b[1] = c * 16.0f;
}

/* 8C04F1F4: the two directions of a text line at an angle (the angle as given): a character's width goes along a
   (16 dots at the angle), the line's height along b (16 dots turned a quarter). Angle 0 gives a = (16, 0) and
   b = (0, 16) without calling the sine and cosine. The position is not used. */
void tm_dirs_angle(NJS_POINT3 *pos, Sint32 angle, Float *a, Float *b)
{
    Float s;
    Float c;

    if (angle == 0) {
        a[0] = 16.0f;
        a[1] = 0.0f;
        b[0] = 0.0f;
        b[1] = 16.0f;
        return;
    }
    s = njSin(angle);
    c = njCos(angle);
    a[0] = c * 16.0f;
    a[1] = s * 16.0f;
    b[0] = s * -16.0f;
    b[1] = c * 16.0f;
}
