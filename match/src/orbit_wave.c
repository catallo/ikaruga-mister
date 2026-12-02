/* orbit_wave.c: the arms' wave (orbit_wave_update, orbit_wave_make: a task (list 3, 0x44 bytes) that makes an arm
   from its record every 21 frames, three of them, then waits for the stage to pass 1150 and goes again on the other
   side); and the serpent segments of stage 1's first boss (serpent_seg_make, serpent_seg_update, serpent_seg_draw,
   serpent_seg_shot_a/_b, serpent_draw): see orbit_wave.h. */
#include "sdk.h"
#include "task.h"
#include "ikmath.h"
#include "aim.h"
#include "collide.h"
#include "object.h"
#include "obj_draw.h"
#include "model.h"
#include "piece_fx.h"
#include "sound.h"
#include "spray.h"
#include "stage_enemy.h"
#include "wisp.h"
#include "serpent.h"
#include "script.h"
#include "orbit_wave.h"

extern Float stage_pos;                             /* 8C1E7D64: the stage's position */
extern void stage_bar_set(void *ev);                /* 8C08FF98: the boss bar from a hit object */
extern HitPart DAT_8c0e16b8[];                      /* 8C0E16B8: a segment's first hit parts */
extern HitPart DAT_8c0e16c0[];                      /* 8C0E16C0: a segment's second hit parts */
extern NJS_POINT3 DAT_8c0e16ac;                     /* 8C0E16AC: the segment's model's place */

/* 8C097C2C: the wave's update. State 0: on frame 20 it makes an arm (from the record at +4), counts it and after the
   third goes to state 1; its timer restarts. State 1: while the stage is at or before 1150 it turns the record to the
   other side and starts over; past it, the wave ends. */
void orbit_wave_update(void *work)
{
    OrbitWave *w = work;
    Uint16 t;

    if (w->state == 0) {
        t = w->timer;
        w->timer = t + 1;
        if (t == 20) {
            pod_spawn((EnemyRec *)&w->rec);
            w->count = w->count + 1;
            if (w->count == 3) {
                w->state = w->state + 1;
            }
            w->timer = 0;
        }
    } else if (w->state == 1) {
        if (stage_pos > 1150.0f) {
            task_end(w);
        } else {
            w->rec.pos[0] = -w->rec.pos[0];
            w->rec.path.amp = -w->rec.path.amp;
            w->rec.tail.unk_00 = w->rec.tail.unk_00 ^ 1;
            w->timer = 0;
            w->count = 0;
            w->state = 0;
        }
    }
}

/* 8C097CCC: makes the wave (task orbit_wave_update, no draw, 0x44 bytes, list 3). Its record: x 20 when the ship
   aim_player_index gives is at x 0 or less (else -20), y 40, the number 0x8000 at +0x10, a speed of (0, -0.4, 0), and
   the x speed (+0.01 for x -20, -0.01 for x 20); the rest is zero. */
void orbit_wave_make(NJS_POINT3 *pos)
{
    OrbitWave *w;

    w = task_create(orbit_wave_update, 0, 0x44, 3);
    if (w != 0) {
        w->state = 0;
        w->timer = 0;
        w->count = 0;
        if (DAT_8c1e7e88[aim_player_index((Float *)pos) & 0xFF]->pos.x > 0.0f) {
            w->rec.pos[0] = -20.0f;
            w->rec.path.amp = 0.01f;
        } else {
            w->rec.pos[0] = 20.0f;
            w->rec.path.amp = -0.01f;
        }
        w->rec.pos[1] = 40.0f;
        w->rec.pos[2] = 0.0f;
        w->rec.unk_0c = 0;
        w->rec.unk_10 = 0x8000;
        w->rec.unk_14 = 0;
        w->rec.path.vel.x = 0.0f;
        w->rec.path.vel.y = -0.4f;
        w->rec.path.vel.z = 0.0f;
        w->rec.path.off = 0.0f;
        w->rec.unk_2c[0] = 0;
        w->rec.unk_2c[1] = 0;
        w->rec.unk_2c[2] = 0;
        w->rec.tail.unk_00 = 0;
        w->rec.tail.kind = 0;
        w->rec.tail.count = 0;
        w->rec.tail.step = 0;
        w->rec.tail.delay = 0;
        w->rec.tail.unk_05 = 0;
        w->rec.tail.flag6 = 0;
        w->rec.tail.flag7 = 0;
    }
}

/* 8C097EC8: a serpent segment's update. Its serpent's task is dying: the segment ends. Else its stage bar takes it; with
   no hit points left it bursts (kill_fx from its place, the serpent loses a segment, the segment ends, a sound); else it
   calls its shot routine. */
void serpent_seg_update(void *work)
{
    SerpentSeg *seg = work;
    Serpent *s = seg->serp;
    NJS_POINT3 pt;

    if (((Task *)s - 1)->dying != 0) {
        task_end(seg);
    } else {
        stage_bar_set(&seg->hit);
        if (seg->hit.hp == 0) {
            pt.x = seg->pos[0];
            pt.y = seg->pos[1];
            pt.z = 0.0f;
            kill_fx(0xC2, (Uint8 *)seg, &pt, (Uint32)s->vel, 1.5f, 5);
            s->count--;
            task_end(seg);
            snd_shot_play((NJS_POINT3 *)seg->pos, 6);
        } else if (seg->fn != 0) {
            seg->fn(seg);
        }
    }
}

/* 8C097DD0: a serpent segment's draw: its model in its serpent's matrix at its place in the row (turned by its angles),
   its place on the screen's field (point_to_field), and, when the serpent has arrived and the model is not drawn, its
   hit object in the list. */
void serpent_seg_draw(void *work)
{
    SerpentSeg *seg = work;
    Serpent *s = seg->serp;
    Uint8 drawn;

    njPushMatrixEx();
    njSetMatrix(0, (NJS_MATRIX *)s->unk_a4);
    njTranslateEx((NJS_POINT3 *)seg->row);
    njRotateZ(0, seg->ang_z);
    njRotateY(0, seg->ang_y);
    drawn = (Uint8)obj_model_draw(0x8000001, 0x20003, (DrawObj *)seg);
    point_to_field(&DAT_8c0e16ac, (NJS_POINT2 *)seg->pos);
    seg->pos[2] = 0.0f;
    njPopMatrixEx();
    if (drawn == 0 && s->arrived != 0) {
        njPushMatrixEx();
        njTranslate(0, seg->pos[0], seg->pos[1], seg->pos[2] - (Float)DAT_8c1e7e90->dist);
        hit_list_add(3, &seg->hit);
        njPopMatrixEx();
    }
}

/* 8C097F84: makes a serpent segment (task serpent_seg_update, draw serpent_seg_draw, 0x70 bytes, list 4) of serpent s:
   its place in the row (three floats), the number w (its turn about z), its shot routine fn, and its hit object (team 0x36,
   or 0x35 when the serpent's team has bit 0; 10 hit points). */
void serpent_seg_make(Serpent *s, Sint32 zero, Float *row, Uint32 w, void (*fn)(void *))
{
    SerpentSeg *seg;

    seg = task_create(serpent_seg_update, serpent_seg_draw, 0x70, 4);
    if (seg != 0) {
        seg->row[0] = row[0];
        seg->row[1] = row[1];
        seg->row[2] = row[2];
        seg->unk_4c = 0;
        seg->ang_y = 0;
        seg->ang_z = w;
        seg->shots = 0;
        seg->serp = s;
        obj_make(seg, &seg->hit, (s->hit_obj.team & 1) ? 0x35 : 0x36, 10, 1, DAT_8c0e16b8, DAT_8c0e16c0);
        seg->fn = fn;
    }
}

/* 8C098030: a segment's shot, the first form: while its serpent is past its swing in (state 3 or more), every 16 frames
   a wisp shot aims from the segment's place (kind 0x22, or 0x11 when its team has bit 0), a piece flies off, and the
   serpent's sound is set to play. */
void serpent_seg_shot_a(void *work)
{
    SerpentSeg *seg = work;
    Serpent *s = seg->serp;
    NJS_POINT3 pt;
    Uint8 n;

    if (s->state > 2) {
        n = seg->shots;
        seg->shots = n + 1;
        if ((n & 0x0F) == 0) {
            pt.x = seg->pos[0];
            pt.y = seg->pos[1];
            pt.z = 0.0f;
            wisp_aim_c(0.5f, (seg->hit.team & 1) ? 0x11 : 0x22, &pt, 0x4000);
            piece_spawn((seg->hit.team & 1) ? 7 : 4, seg, (NJS_POINT3 *)seg->pos, 0.375f, 5.0f);
            s->sound = 1;
        }
    }
}

/* 8C0980E4: a segment's shot, the second form: as serpent_seg_shot_a, but the wisp shot turns the other way (-0x4000)
   and the serpent's sound is not set. */
void serpent_seg_shot_b(void *work)
{
    SerpentSeg *seg = work;
    Serpent *s = seg->serp;
    NJS_POINT3 pt;
    Uint8 n;

    if (s->state > 2) {
        n = seg->shots;
        seg->shots = n + 1;
        if ((n & 0x0F) == 0) {
            pt.x = seg->pos[0];
            pt.y = seg->pos[1];
            pt.z = 0.0f;
            wisp_aim_c(0.5f, (seg->hit.team & 1) ? 0x11 : 0x22, &pt, -0x4000);
            piece_spawn((seg->hit.team & 1) ? 7 : 4, seg, (NJS_POINT3 *)seg->pos, 0.375f, 5.0f);
        }
    }
}

/* 8C098318: a serpent's draw: its place and angles (its x turned by a half turn), its model's nodes (moved by its frame),
   its matrix kept, the model of its hit object (its flags from the team's bit 1, its id from the serpent's form), and its
   hit object in the list when it is not hit and has arrived. */
void serpent_draw(void *work)
{
    Serpent *s = work;

    njPushMatrixEx();
    njTranslate(0, s->pos[0], s->pos[1], s->pos[2] - (Float)DAT_8c1e7e90->dist);
    njRotateX(0, 0x4000);
    njRotateX(0, s->ang[0]);
    njRotateY(0, s->ang[1]);
    njRotateZ(0, s->ang[2]);
    njPushMatrixEx();
    s->hit = (Uint8)obj_model_draw_nodes_motion(s->frame, 0x8000001, 0x20000, (DrawObj *)&s->hit_obj, s->nodes, s, 0);
    njTranslate(0, 0.0f, 0.0f, 12.7f);
    njGetMatrix((NJS_MATRIX *)s->unk_a4);
    model_draw(((s->hit_obj.team & 2) ? 0x10000 : 0) | 1, (s->mode == 0) ? 0x20002 : 0x20001);
    njPopMatrixEx();
    if (s->hit == 0 && s->arrived != 0) {
        hit_list_add(3, &s->hit_obj);
    }
    njPopMatrixEx();
}
