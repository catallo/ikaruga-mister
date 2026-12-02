/* bar_quad.c: the stage's progress bar: a quad set from two places along the bar, and the bar's draw (the three
   quads of its work, as the update at 8C08FD34 makes them) */
#include "sdk.h"
#include "game.h"
#include "sprite.h"
#include "bar_quad.h"

/* the bar's work (stage_bar.h's StageBar): three quads of four vertices (x, y, z, colour), then these */
typedef struct BarWork {
    NJS_POLYGON_VTX q[3][4];
    Uint16 start;                   /* +0xC0 */
    Uint16 end;                     /* +0xC2 */
    Uint16 timer;                   /* +0xC4 */
    Uint8 state;                    /* +0xC6 */
} BarWork;

/* 8C08FC3C: a bar quad: a strip from y = from + 40 to y = to + 40, x 612 to 608 (slanted), all one colour */
void bar_quad_set(NJS_POLYGON_VTX *q, Uint32 colour, Uint16 from, Uint16 to)
{
    q[0].x = 612.0f;
    q[0].y = (Float)(from + 40);
    q[1].x = 608.0f;
    q[1].y = q[0].y;
    q[2].x = q[0].x;
    q[2].y = (Float)(to + 40);
    q[3].x = q[1].x;
    q[3].y = q[2].y;
    q[3].col = colour;
    q[2].col = colour;
    q[1].col = colour;
    q[0].col = colour;
}

/* 8C08FC9C: the bar's draw (not in the attract): in states 0 and 1 the done part (if there is any), the section's
   part and the rest of the stage (if the section ends before 400); in state 2 the last quad only */
void stage_bar_draw(void *work)
{
    BarWork *b = work;

    if (g_attract_q == 0) {
        draw_blend(0);
        switch (U8(b->state)) {
        case 0:
        case 1:
            if (b->start != 0) {
                njDrawPolygon(b->q[0], 4, 0);
            }
            njDrawPolygon(b->q[1], 4, 0);
            if (b->end < 400) {
                njDrawPolygon(b->q[2], 4, 1);
            }
            break;
        case 2:
            njDrawPolygon(b->q[2], 4, 1);
            break;
        }
    }
}
