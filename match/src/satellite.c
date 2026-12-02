/* satellite.c: a satellite part that rides round its parent: its place is the parent's, then moved on a circle of the
   parent's radius, the angle being the satellite's motion number << 14 plus the parent's angle. */
#include "sdk.h"
#include "satellite.h"

/* 8C0AD754: the satellite's place: the parent's place (x, y, z), then x += radius * sin(angle) and y += radius *
   cos(angle), angle = (motion << 14) + the parent's angle */
void satellite_place(Satellite *s)
{
    SatParent *par = s->parent;
    Sint32 angle;

    s->pos.x = par->pos.x;
    s->pos.y = par->pos.y;
    s->pos.z = par->pos.z;
    angle = s->motion * 0x4000;
    s->pos.x = par->scale * njSin(angle + par->angle) + s->pos.x;
    s->pos.y = par->scale * njCos(angle + par->angle) + s->pos.y;
}
