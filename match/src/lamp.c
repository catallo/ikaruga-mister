/* lamp.c: a lamp's draw (lamp.h) */
#include "sdk.h"
#include "task.h"
#include "camera.h"
#include "collide.h"
#include "sprite.h"
#include "game.h"
#include "lamp.h"

/* 8C0B5CD8: a lamp's draw (task lamp_draw, list 4, work 0x7C): its sprite at its place (z less the camera's distance)
   with its depth flickered by 5e-5 a frame (the sign by its team's bit 0 and the frame's bit 0), then its hit object
   is added to side 4 */
void lamp_draw(void *work)
{
    Lamp *w = work;
    Float depth;

    njPushMatrixEx();
    njTranslate(0, w->pos.x, w->pos.y, w->pos.z - (Float)DAT_8c1e7e90->dist);
    depth = w->depth;
    if ((w->hit.team & 1) == (g_frame & 1)) {
        depth = depth - 5e-05f;
    } else {
        depth = depth + 5e-05f;
    }
    sprite_draw_here_z(depth, w->flags, w->sprite + w->index, w->scale, w->angle);
    hit_list_add(4, &w->hit);
    njPopMatrixEx();
}
