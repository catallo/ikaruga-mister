/* boss2_near.c: a piece of the second boss drawn nearer the camera (boss2_near_draw, the draw of a boss2 near task).
   Its matrix is pushed, its place (x, y, z less the camera's distance) and its angles set (X a right angle, Y and Z by
   its angles), the matrix kept at +0x8C, and its model drawn (motion 0x30002 at its frame, its hit object), the draw's
   answer kept in its culled byte. */
#include "sdk.h"
#include "camera.h"
#include "obj_draw.h"
#include "boss2_near.h"

/* 8C0AAF84: the piece's draw */
void boss2_near_draw(void *work)
{
    Boss2Near *w = work;

    njPushMatrixEx();
    njTranslate(0, w->p.pos.x, w->p.pos.y, w->p.pos.z - (Float)DAT_8c1e7e90->dist);
    njRotateX(0, 0x4000);
    njRotateY(0, w->p.rot_y);
    njRotateZ(0, w->p.rot_z);
    njGetMatrix(&w->matrix);
    w->p.culled = obj_model_draw_motion(w->frame, 0x8000001, 0x30002, (DrawObj *)&w->p.hit, 0);
    njPopMatrixEx();
}
