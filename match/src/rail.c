/* rail.c: a piece that runs along a rail (rail.h). rail_make takes the spec and the path for its kind; each frame
   rail_update runs its mover, moves it along the path (rail_advance, pausing at the corners), lays its slots' points
   (rail_points), fires a slot's beam when its gate and its probe are set (lbeam_make, and a zap for the sound), and
   places its one-shot sound and its area. The probe task (rail_probe_update) tests the slots' points each frame. */
#include "sdk.h"
#include "task.h"
#include "camera.h"
#include "sound.h"
#include "collide.h"
#include "model.h"
#include "area.h"
#include "body.h"
#include "rail.h"
#ifndef __MWERKS__
Sint32 rail_mover_0(void *w), rail_mover_1(void *w), rail_mover_2(void *w), rail_mover_3(void *w);   /* natively, rail_make names them */
#endif

/* 8C0AF408: the probe task (list 3, work 4 bytes: the rail): each slot's point is tested against the areas, and its
   probe byte is 1 when the point is outside them. Ends with the rail */
void rail_probe_update(void *work)
{
    Rail *w = *(Rail **)work;
    Sint32 i;

    if (((Task *)w - 1)->dying == 0) {
        for (i = 0; i < 4; i++) {
            w->probe[i] = (Uint8)area_probe((Float *)&w->hit[i]) ^ 1;
        }
    } else {
        task_end(work);
    }
}

/* 8C0AF464: makes the rail's probe task (rail_probe_update, list 3) with the rail in it */
void rail_probe_make(Rail *w)
{
    void *p = task_create(rail_probe_update, 0, 4, 3);

    if (p != 0) {
        *(Rail **)p = w;
    }
}

/* 8C0AF48C: sets the rail's path and its count, and works out the path's lengths: each point's cum is the length of
   the path up to it, each point's seg the length of its segment (|dx| + |dy| to the next point) */
void rail_path_set(Rail *w, RailPoint *path, Uint8 count)
{
    Sint32 i;
    Float cum = 0.0f;
    Float dx, dy;

    w->path = path;
    w->count = count;
    for (i = 1; i < w->count; i++) {
        dx = path[i].x - path[i - 1].x;
        dy = path[i].y - path[i - 1].y;
        if (dx < 0.0f) {
            dx = -dx;
        }
        if (dy < 0.0f) {
            dy = -dy;
        }
        path[i - 1].seg = dx + dy;
        cum = cum + path[i - 1].seg;
        path[i].cum = cum;
    }
}

/* 8C0AF538: the rail's matrix: its place and its spin; the slots' points (fire from the constant point 8C0EE9D8,
   hit from 8C0EE9E4), each turned a quarter round from the last; each slot's angle is kept at +0x84 */
void rail_points(Rail *w)
{
    NJS_VECTOR a, b;
    Sint32 ang;
    Sint32 i;

    njPushMatrixEx();
    a = *(NJS_VECTOR *)0x8C0EE9D8;
    b = *(NJS_VECTOR *)0x8C0EE9E4;
    njTranslateEx((NJS_VECTOR *)&w->pos);
    njRotateZ(0, w->spin);
    ang = w->spin + 0x8000;
    for (i = 0; i < 4; i++) {
        njCalcPointEx(&a, &w->fire[i]);
        njCalcPointEx(&b, &w->hit[i]);
        w->angle[i] = ang;
        njRotateZ(0, 0x4000);
        ang = ang + 0x4000;
    }
    njPopMatrixEx();
}

/* 8C0AF614: the rail's advance along its path: its distance grows by its speed; when that crosses a corner it stops
   at the corner's distance, its speed is 0 and it waits 15 frames (the timer). Its place is its base plus the point
   on the path (the segment's two ends, by the distance into it; the last point at the path's end) */
void rail_advance(Rail *w)
{
    Uint8 k, s;
    Uint32 idx;
    Float d, t, fx, fy;

    k = 1;
    while (k < w->count && w->path[k].cum <= w->dist) {
        k++;
    }
    w->dist = w->dist + w->speed;
    d = w->dist;
    s = 1;
    while (s < w->count && w->path[s].cum <= d) {
        s++;
    }
    if ((Uint8)(k - 1) != (Uint8)(s - 1)) {
        w->dist = w->path[s - 1].cum;
        w->speed = 0.0f;
        w->timer = 15;
    }
    idx = (Uint8)(s - 1);
    if (idx == w->count - 1) {
        fx = w->path[idx].x;
        fy = w->path[idx].y;
    } else {
        t = (d - w->path[idx].cum) / w->path[idx].seg;
        fx = w->path[idx + 1].x * t + w->path[idx].x * (1.0f - t);
        fy = w->path[idx + 1].y * t + w->path[idx].y * (1.0f - t);
    }
    w->pos.x = w->base[0] + fx;
    w->pos.y = w->base[1] + fy;
}

/* 8C0AF768: the rail's draw: its model (0x8000000, 0x80003) at its place less the camera's distance, turned about X;
   its draw result is kept */
void rail_draw(void *work)
{
    Rail *w = work;

    njPushMatrixEx();
    njTranslate(0, w->pos.x, w->pos.y, w->pos.z - (Float)DAT_8c1e7e90->dist);
    njRotateX(0, 0x4000);
    w->model = (Uint8)model_draw(0x8000000, 0x80003);
    njPopMatrixEx();
}

/* 8C0AF7EC: the zap task (list 3, work 8): counts its frames down with its rail alive; at 0 the rail's one-shot
   sound is restarted at the rail's place (its old one stopped). Ends with the rail */
void rail_zap_update(void *work)
{
    RailZap *z = work;
    Rail *w = z->rail;

    if (((Task *)w - 1)->dying == 0) {
        z->frames = z->frames - 1;
        if (z->frames == 0) {
            if (w->shot_port != -1) {
                snd_shot_stop(w->shot_port);
                w->shot_port = -1;
            }
            w->shot_port = snd_shot_play(&w->pos, 0x100);
        }
    } else {
        task_end(work);
    }
}

/* 8C0AF858: makes the zap task (rail_zap_update, list 3) for the rail, counting frames */
void rail_zap_make(Rail *w, Sint16 frames)
{
    RailZap *z = task_create(rail_zap_update, 0, 8, 3);

    if (z != 0) {
        z->rail = w;
        z->frames = frames;
    }
}

/* 8C0AF88C: the rail's update (task rail_draw, list 1): its mover (+0xA8) ends it when it says so, its one-shot sound
   is faded when it ends. Else its base drops a frame; its speed rises by 0.01 a frame to its maximum (after the timer);
   it advances and lays its slots. Each slot waits for its gate and probe: a slot that is set and whose gate and probe
   are both on fires a beam (side 0x11 for the even slots, 0x22 for the odd) and a zap; a slot that has fired is
   re-armed (0x80) once its gate and probe clear. A busy slot keeps the one-shot sound, which otherwise fades; it
   moves with the rail; the rail's area is added while it is between -50 and 50 high */
void rail_update(void *work)
{
    Rail *w = work;
    Uint8 busy = 0;
    Sint32 i;

    if (w->step(w) != 0) {
        if (w->shot_port != -1) {
            snd_shot_fade(w->shot_port, 120);
            w->shot_port = -1;
        }
        task_end(w);
        return;
    }
    w->base[1] = w->base[1] + *(Float *)0x8C200DF4;
    if (w->timer == 0) {
        if (w->speed < w->speed_max) {
            w->speed = w->speed + 0.01f;
            if (w->speed_max < w->speed) {
                w->speed = w->speed_max;
            }
        }
    } else {
        w->timer = w->timer - 1;
    }
    rail_advance(w);
    rail_points(w);
    for (i = 0; i < 4; i++) {
        if (w->slot[i] == 0) {
            if ((w->gate[i] & w->probe[i]) == 0) {
                w->slot[i] = 0x80;
            } else {
                busy = 1;
            }
        } else if ((w->gate[i] & w->probe[i]) != 0) {
            Uint8 side = (i & 1) == 0 ? 0x11 : 0x22;

            w->slot[i] = 0;
            lbeam_make(0.5f, 0, side, (Sint32)w, (Sint32)&w->fire[i], (Sint32)&w->angle[i],
                       (Sint32)&w->slot[i], 60);
            rail_zap_make(w, 5);
        }
    }
    if (!busy && w->shot_port != -1) {
        snd_shot_fade(w->shot_port, 120);
        w->shot_port = -1;
    }
    if (w->shot_port != -1) {
        snd_shot_move(w->shot_port, &w->pos);
    }
    if (w->pos.y < 50.0f && -50.0f < w->pos.y) {
        area_add((Float *)&w->pos, (Area *)&w->box);
    }
}

/* 8C0AFA70: the mover of kind 0 (a two-point path). Phase 0 sets the speed (and its maximum) to 0.1; phase 1 opens the
   four gates once the rail is past 10; phase 2 shuts them once it is past 50; phase 3 ends the rail once its model is
   drawn (rail_draw sets it). Other phases do nothing */
Sint32 rail_mover_0(void *work)
{
    Rail *w = work;

    switch (w->phase) {
    case 0:
        w->speed = 0.1f;
        w->speed_max = 0.1f;
        w->phase++;
        break;
    case 1:
        if (w->dist > 10.0f) {
            w->gate[3] = 1;
            w->gate[2] = 1;
            w->gate[1] = 1;
            w->gate[0] = 1;
            w->phase++;
        }
        break;
    case 2:
        if (w->dist > 50.0f) {
            w->gate[3] = 0;
            w->gate[2] = 0;
            w->gate[1] = 0;
            w->gate[0] = 0;
            w->phase++;
        }
        break;
    case 3:
        if (w->model != 0) {
            return 1;
        }
        break;
    }
    return 0;
}

/* 8C0AFB24: the mover of kind 1 (a six-point path): as rail_mover_0, with speed 0.125, the gates opened past 40 and
   shut past 140 */
Sint32 rail_mover_1(void *work)
{
    Rail *w = work;

    switch (w->phase) {
    case 0:
        w->speed = 0.125f;
        w->speed_max = 0.125f;
        w->phase++;
        break;
    case 1:
        if (w->dist > 40.0f) {
            w->gate[3] = 1;
            w->gate[2] = 1;
            w->gate[1] = 1;
            w->gate[0] = 1;
            w->phase++;
        }
        break;
    case 2:
        if (w->dist > 140.0f) {
            w->gate[3] = 0;
            w->gate[2] = 0;
            w->gate[1] = 0;
            w->gate[0] = 0;
            w->phase++;
        }
        break;
    case 3:
        if (w->model != 0) {
            return 1;
        }
        break;
    }
    return 0;
}

/* 8C0AFBD8: the mover of kind 2 (a seven-point path). Phase 0 clears the frame count; phase 1 counts frames and, past
   250, sets the speed (and its maximum) to 0.15; phase 2 opens the gates past 50; phase 3 shuts the gate 2 past 90;
   phase 4 opens it past 120; phase 5 shuts it past 190; phase 6 ends the rail once its model is drawn */
Sint32 rail_mover_2(void *work)
{
    Rail *w = work;
    Uint16 n;

    switch (w->phase) {
    case 0:
        w->counter = 0;
        w->phase++;
        break;
    case 1:
        n = w->counter;
        w->counter = n + 1;
        if (n > 250) {
            w->speed = 0.15f;
            w->speed_max = 0.15f;
            w->phase++;
        }
        break;
    case 2:
        if (w->dist > 50.0f) {
            w->gate[3] = 1;
            w->gate[2] = 1;
            w->gate[1] = 1;
            w->gate[0] = 1;
            w->phase++;
        }
        break;
    case 3:
        if (w->dist > 90.0f) {
            w->gate[2] = 0;
            w->phase++;
        }
        break;
    case 4:
        if (w->dist > 120.0f) {
            w->gate[2] = 1;
            w->phase++;
        }
        break;
    case 5:
        if (w->dist > 190.0f) {
            w->gate[2] = 0;
            w->phase++;
        }
        break;
    case 6:
        if (w->model != 0) {
            return 1;
        }
        break;
    }
    return 0;
}

/* 8C0AFD10: the mover of kind 3 (a twelve-point path). Phase 0 counts 15 frames, then sets the speed (and its maximum)
   to 0.15 and clears the count; phase 1 opens the gates past 37.5; phase 2 shuts gate 2 past 77.5; phase 3 shuts all
   four gates once the rail is 197.5 or more along; phase 4 ends the rail once its model is drawn */
Sint32 rail_mover_3(void *work)
{
    Rail *w = work;

    switch (w->phase) {
    case 0:
        w->counter = w->counter + 1;
        if (w->counter == 15) {
            w->speed = 0.15f;
            w->speed_max = 0.15f;
            w->counter = 0;
            w->phase++;
        }
        break;
    case 1:
        if (w->dist > 37.5f) {
            w->gate[3] = 1;
            w->gate[2] = 1;
            w->gate[1] = 1;
            w->gate[0] = 1;
            w->phase++;
        }
        break;
    case 2:
        if (w->dist > 77.5f) {
            w->gate[2] = 0;
            w->phase++;
        }
        break;
    case 3:
        if (w->dist >= 197.5f) {
            w->gate[3] = 0;
            w->gate[2] = 0;
            w->gate[1] = 0;
            w->gate[0] = 0;
            w->phase++;
        }
        break;
    case 4:
        if (w->model != 0) {
            return 1;
        }
        break;
    }
    return 0;
}

/* 8C0AFE0C: makes a rail (rail_update, rail_draw, work 0xDC, list 1) from its spec: its place (and its base), its spin,
   its probe's task, its mover and path by the spec's kind (0 to 3), its slots all set to 1 (armed when they clear) */
void rail_make(RailSpec *spec)
{
    Rail *w = task_create(rail_update, rail_draw, 0xDC, 1);

    if (w == 0) {
        return;
    }
    w->phase = 0;
    w->counter = 0;
    w->model = 0;
    w->pos.x = spec->pos.x;
    w->base[0] = spec->pos.x;
    w->pos.y = spec->pos.y;
    w->base[1] = spec->pos.y;
    w->pos.z = spec->pos.z;
    w->base[2] = spec->pos.z;
    w->unk_b8 = spec->unk_0c;
    w->spin = spec->spin;
    w->unk_c0 = spec->unk_14;
    w->shot_port = -1;
    w->dist = 0.0f;
    w->speed = 0.0f;
    w->speed_max = 0.0f;
    w->timer = 0;
    box_init((HitBox *)&w->box, (Float *)0x8C0EEBA0, 8);
    if (spec->kind == 0) {
#ifdef __MWERKS__
        w->step = (Sint32 (*)(void *))0x8C0AFA70;      /* the game's value (the test compares it) */
#else
        w->step = (Sint32 (*)(void *))rail_mover_0;       /* natively, by name */
#endif
        rail_path_set(w, (RailPoint *)0x8C0EE9F0, 2);
    } else if (spec->kind == 1) {
#ifdef __MWERKS__
        w->step = (Sint32 (*)(void *))0x8C0AFB24;      /* the game's value (the test compares it) */
#else
        w->step = (Sint32 (*)(void *))rail_mover_1;       /* natively, by name */
#endif
        rail_path_set(w, (RailPoint *)0x8C0EEA10, 6);
    } else if (spec->kind == 2) {
#ifdef __MWERKS__
        w->step = (Sint32 (*)(void *))0x8C0AFBD8;      /* the game's value (the test compares it) */
#else
        w->step = (Sint32 (*)(void *))rail_mover_2;       /* natively, by name */
#endif
        rail_path_set(w, (RailPoint *)0x8C0EEA70, 7);
    } else if (spec->kind == 3) {
#ifdef __MWERKS__
        w->step = (Sint32 (*)(void *))0x8C0AFD10;      /* the game's value (the test compares it) */
#else
        w->step = (Sint32 (*)(void *))rail_mover_3;       /* natively, by name */
#endif
        rail_path_set(w, (RailPoint *)0x8C0EEAE0, 12);
    }
    rail_points(w);
    rail_probe_make(w);
    w->probe[3] = 0;
    w->probe[2] = 0;
    w->probe[1] = 0;
    w->probe[0] = 0;
    w->gate[3] = 0;
    w->gate[2] = 0;
    w->gate[1] = 0;
    w->gate[0] = 0;
    w->slot[3] = 1;
    w->slot[2] = 1;
    w->slot[1] = 1;
    w->slot[0] = 1;
}
