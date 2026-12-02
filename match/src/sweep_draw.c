/* sweep_draw.c: the sweep bar's draw (the work of sweep_bar.h): its right strip always, its left strip only while
   the sweep is short of 640, each as a quad, with draw_blend 0 */
#include "sdk.h"
#include "sprite.h"
#include "sweep_bar.h"
#include "sweep_draw.h"

/* 8C09D524: the sweep bar's draw: blending 0; the left strip (while the sweep is under 640), then the right one */
void sweep_bar_draw(void *work)
{
    SweepBar *b = work;

    draw_blend(0);
    if (b->sweep < 640.0f) {
        njDrawPolygon2DExStart(0);
        njDrawPolygon2DExSetData((NJS_POLYGON_VTX *)&b->strip_a[0], 4);
        njDrawPolygon2DExEnd();
    }
    njDrawPolygon2DExStart(1);
    njDrawPolygon2DExSetData((NJS_POLYGON_VTX *)&b->strip_b[0], 4);
    njDrawPolygon2DExEnd();
}
