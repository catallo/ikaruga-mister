/* rank_rows.c: the ranking's rows (rank_rows.h): the reset of the rows that are sliding (rank_rows_reset), the check that
   a waiting row has reached the bar (rank_rows_near), and each row's slide in, hold and slide out (rank_rows_slide). */
#include "sdk.h"
#include "rank_rows.h"

/* 8C0D2048: the 21 rows: a row sliding in or holding (1, 2) is shown (level 255, slide 0) and waits as 3; a row
   sliding out (4) is hidden and waits as 0 */
void rank_rows_reset(RankRow *r)
{
    Sint32 n = RANK_ROWS;

    do {
        if (r->state == 1 || r->state == 2) {
            r->alpha = 0xFF;
            r->slide = 0;
            r->state = 3;
        } else if (r->state == 4) {
            r->alpha = 0;
            r->state = 0;
        }
        n--;
        r++;
    } while (n > 0);
}

/* 8C0D2088: a row waiting (0 or 3) whose place is within the bar's half height (height / 2) and 8 of its centre
   (top + height / 2) goes on to the next state */
void rank_rows_near(Float top, Float height, RankRow *r)
{
    Sint32 n = RANK_ROWS;
    Float half, d;

    do {
        if (r->state == 0 || r->state == 3) {
            half = height / 2.0f;
            d = (top + half) - (r->y + 8.0f);
            if (d < 0.0f) {
                d = -d;
            }
            if (half < 0.0f) {
                half = -half;
            }
            if (d <= half + 8.0f) {
                r->state = r->state + 1;
            }
        }
        n--;
        r++;
    } while (n > 0);
}

/* 8C0D20E0: each row's slide: 1 raises its level and its slide by up to 18 a frame to 255 (then 2); 2 lowers the slide
   by up to 24 a frame to 0 (then 3); 4 lowers the level by up to 18 a frame to 0 (then waits as 0) */
void rank_rows_slide(RankRow *r)
{
    Sint32 n = RANK_ROWS;
    Sint32 step;
    Uint8 b;

    do {
        if (r->state == 1) {
            step = 0xFF - r->alpha;
            if (step > 18) {
                step = 18;
            }
            r->alpha = r->alpha + step;
            step = 0xFF - r->slide;
            if (step > 18) {
                step = 18;
            }
            r->slide = r->slide + step;
            if (r->slide == 0xFF) {
                r->state = r->state + 1;
            }
        } else if (r->state == 2) {
            b = r->slide;
            if (b > 24) {
                b = 24;
            }
            r->slide = r->slide - b;
            if (r->slide == 0) {
                r->state = r->state + 1;
            }
        } else if (r->state == 4) {
            b = r->alpha;
            if (b > 18) {
                b = 18;
            }
            r->alpha = r->alpha - b;
            if (r->alpha == 0) {
                r->state = 0;
            }
        }
        n--;
        r++;
    } while (n > 0);
}
