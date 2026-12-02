/* fx44.c: the draws of the 0x44-byte effect task (its update, 8C08C36C, is not here): its sprite drawn at its place
   in front of the camera, at a depth (near, or z), or at the place the matrix has (here) */
#include "sdk.h"
#include "sprite.h"
#include "camera.h"
#include "fx44.h"

/* 8C08C228: the sprite drawn a little nearer than its place (dz) */
void fx44_draw_near(void *work)
{
    Fx44 *w = work;

    njPushMatrixEx();
    *((Uint8 *)&draw_color_a + 3) = w->alpha;
    njTranslate(0, w->pos.x, w->pos.y, w->pos.z - (Float)DAT_8c1e7e90->dist);
    sprite_draw_here_nearer(w->z, w->flags, w->sprite, (NJS_POINT2 *)w->scale, w->angle);
    njPopMatrixEx();
}

/* 8C08C2A0: the sprite drawn at the depth z */
void fx44_draw_z(void *work)
{
    Fx44 *w = work;

    njPushMatrixEx();
    *((Uint8 *)&draw_color_a + 3) = w->alpha;
    njTranslate(0, w->pos.x, w->pos.y, w->pos.z - (Float)DAT_8c1e7e90->dist);
    sprite_draw_here_z(w->z, w->flags, w->sprite, (NJS_POINT2 *)w->scale, w->angle);
    njPopMatrixEx();
}

/* 8C08C318: the sprite drawn at the place the matrix has (njTranslateEx from its place) */
void fx44_draw_here(void *work)
{
    Fx44 *w = work;

    njPushMatrixEx();
    *((Uint8 *)&draw_color_a + 3) = w->alpha;
    njTranslateEx(&w->pos);
    sprite_draw_here(w->flags, w->sprite, (NJS_POINT2 *)w->scale, w->angle);
    njPopMatrixEx();
}
