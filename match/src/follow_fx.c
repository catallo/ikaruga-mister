/* follow_fx.c: a sprite that follows a place (the one a task keeps) while a track of sprite ids plays: its scale's
   x turns over by chance each frame; it ends with its owner or at the track's end */
#include "sdk.h"
#include "task.h"
#include "sprite.h"
#include "script.h"
#include "follow_fx.h"

extern Sint32 rand16(void);                            /* 8C079530 */

/* the four tracks, each 4 steps of a sprite id (0x10700 + n) held 1 or 2 frames; the last starts again */
TrackStep follow_tracks[4][4] = {
    { { 0x10700, 1 }, { 0x10701, 1 }, { 0x10702, 1 }, { 0x10703, 0x80000001 } },
    { { 0x10704, 2 }, { 0x10705, 2 }, { 0x10706, 2 }, { 0x10707, 0x80000002 } },
    { { 0x10708, 2 }, { 0x10709, 2 }, { 0x1070A, 2 }, { 0x1070B, 0x80000002 } },
    { { 0x1070C, 2 }, { 0x1070D, 2 }, { 0x1070E, 2 }, { 0x1070F, 0x80000002 } },
};

/* 8C08E4A4: the follow's draw: its sprite (the track's value) at its place, which is moved back by the camera's distance */
void follow_draw(void *work)
{
    Follow *w = work;

    njPushMatrixEx();
    ((Uint8 *)&draw_color_a)[3] = w->alpha;
    njTranslate(0, w->pos.x, w->pos.y, w->pos.z - (Float)DAT_8c1e7e90->dist);
    sprite_draw_here_z(w->depth, w->flags, w->track.value, (NJS_POINT2 *)w->scale, w->angle);
    njPopMatrixEx();
}

/* 8C08E514: the follow's update: ends with its owner (else it takes its owner's place) or when the track ends;
   it turns its scale over by chance */
void follow_update(void *work)
{
    Follow *w = work;
    Task *owner;

    if (w->owner != 0) {
        owner = (Task *)w->owner - 1;
        if (owner->dying != 0) {
            task_end(w);
            return;
        }
        w->pos.x = w->place[0];
        w->pos.y = w->place[1];
        w->pos.z = w->place[2];
    }
    if (track_step(&w->track) != 0) {
        task_end(w);
        return;
    }
    if ((rand16() & 1) != 0) {
        w->scale[0] = w->scale[0] * -1.0f;
    }
}

/* 8C08E598: makes a follow (task follow_update/follow_draw, work 0x38, list 4) at pos, following it from owner if
   there is one; kind & 3 picks its track, kind & 0x80 its depth */
Follow *follow_create(Uint8 kind, Uint32 flags, void *owner, Float *pos, Float *scale, Sint32 angle)
{
    Follow *w;

    w = task_create(follow_update, follow_draw, 0x38, 4);
    if (w != 0) {
        w->unk_01 = 0;
        if (owner != 0) {
            w->owner = owner;
            w->place = pos;
        } else {
            w->place = 0;
            w->owner = 0;
        }
        w->pos.x = pos[0];
        w->pos.y = pos[1];
        w->pos.z = pos[2];
        w->flags = flags;
        if (scale != 0) {
            w->scale[0] = scale[0];
            w->scale[1] = scale[1];
        } else {
            w->scale[0] = 1.0f;
            w->scale[1] = 1.0f;
        }
        w->angle = angle;
        w->alpha = 0xFF;
        switch (kind & 3) {
        case 0:
            track_start(&w->track, follow_tracks[0]);
            break;
        case 1:
            track_start(&w->track, follow_tracks[1]);
            break;
        case 2:
            track_start(&w->track, follow_tracks[2]);
            break;
        case 3:
            track_start(&w->track, follow_tracks[3]);
            break;
        }
        if ((kind & 0x80) == 0) {
            w->depth = 1.001f;
        } else {
            w->depth = 1.0001f;
        }
    }
    return w;
}
