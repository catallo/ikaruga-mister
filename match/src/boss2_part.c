/* boss2_part.c: a part of the second boss that carries a model and two sounds. boss2_part_make (task boss2_part_update,
   draw boss2_part_draw, work 0x88 + the extra, list 3) takes its spec, sets its place and its track block, and its end
   (boss2_part_end) stops the two sounds. Each frame the update either ends the part when its hit points have run out
   (kill_fx_b and a sound) or runs its mover (+0x80: boss2_part_track, which plays the track's sounds) and places it. */
#include "sdk.h"
#include "task.h"
#include "camera.h"
#include "sound.h"
#include "collide.h"
#include "motion.h"
#include "obj_draw.h"
#include "body.h"
#include "stage_bar.h"
#include "spray.h"
#include "boss2_part.h"

/* 8C0AA548: a part's end: stops its one-shot sound and its MIDI sound */
void boss2_part_end(void *work)
{
    Boss2Part *w = work;

    snd_shot_stop(w->shot_port);
    snd_midi_stop(w->midi_port);
}

/* 8C0AA424: places the part's point (place) at its own place and angle: the matrix with its translation and its
   turn about Z, and the constant point from the data (DAT_8c0e88c4) taken through it */
void boss2_part_point(Boss2Part *w)
{
    Uint32 v[3];

    njPushMatrixEx();
    v[0] = *(Uint32 *)0x8C0E88C4;
    v[1] = *(Uint32 *)0x8C0E88C8;
    v[2] = *(Uint32 *)0x8C0E88CC;
    njTranslateEx((NJS_VECTOR *)&w->p.pos);
    njRotateZ(0, w->p.rot_y);
    njCalcPointEx((NJS_VECTOR *)v, &w->place);
    njPopMatrixEx();
}

/* 8C0AA360: the part's draw: its model at its place and angles (drawn with its motion at its frame); its hit object
   goes in side 3's list when the model was drawn */
void boss2_part_draw(void *work)
{
    Boss2Part *w = work;

    njPushMatrixEx();
    njTranslate(0, w->p.pos.x, w->p.pos.y, w->p.pos.z - (Float)DAT_8c1e7e90->dist);
    njRotateX(0, 0x4000);
    njRotateY(0, w->p.rot_y);
    njRotateZ(0, w->p.rot_z);
    njPushMatrixEx();
    w->p.culled = obj_model_draw_motion(w->frame, 0x8000003, 0x20000, (DrawObj *)&w->p.hit, w->motion);
    njPopMatrixEx();
    if (w->p.culled == 0) {
        hit_list_add(3, &w->p.hit);
    }
    njPopMatrixEx();
}

/* 8C0AA484: the part's update: its stage event (stage_bar_set); with its hit points run out, it bursts (kill_fx_b,
   a sound) and ends; else its mover runs (ends the part when it says so), and it is placed, its one-shot sound
   follows it and its motion steps */
void boss2_part_update(void *work)
{
    Boss2Part *w = work;

    stage_bar_set(&w->p.hit);
    if (*(Uint16 *)((Uint8 *)w + 0x30) == 0) {
        kill_fx_b(0, (Uint8 *)&w->p.hit, &w->p.pos, &w->p.vel, 0.625f, 10);
        snd_shot_play(&w->p.pos, 0x115);
        task_end(w);
        return;
    }
    if (w->step(w) != 0) {
        task_end(w);
        return;
    }
    boss2_part_point(w);
    if (w->shot_port != -1) {
        snd_shot_move(w->shot_port, &w->place);
    }
    motion_step(w->mflags, 0x20000, w->motion, &w->frame, 1.0f);
}

/* 8C0AA570: makes a part (task boss2_part_update, draw boss2_part_draw, work 0x88 + extra, list 3) from the spec: its
   fields cleared, its common part made from the spec (part_make, 20), its place, no sounds yet; its track block is the
   room at +0x88. Returns the part (0 when there is no room) */
Boss2Part *boss2_part_make(Sint32 *spec, Uint32 extra)
{
    Boss2Part *w = task_create(boss2_part_update, boss2_part_draw, 0x88 + extra, 3);

    if (w == 0) {
        return 0;
    }
    *(void (**)(void *))((Uint8 *)w - 0xC) = boss2_part_end;
    w->phase = 0;
    w->mflags = 1;
    w->motion = 0;
    w->frame = 0.0f;
    part_make((Uint8 *)w, spec, 20, 0x8C0E88E0, 0x8C0E88F8);
    w->unk_6b = 0;
    boss2_part_point(w);
    w->shot_port = -1;
    w->midi_port = -1;
    w->track = (Boss2PartTrack *)((Uint8 *)w + 0x88);
    return w;
}

/* 8C0AA614: the part's mover, run each frame by its update (its track): at the track's frame total - 30 it winds its
   motion down (motion 1, flags 0); at the total it starts its MIDI sound and lbeam_make_half; at total + 60 its
   one-shot sound; at the fade frame it fades that sound (72 frames) and winds down (flags 2). Its phases: 0 holds
   for hold0 frames; 1 slows its x speed by 0.95 a frame for hold1 frames; 2 rises by 0.01 a frame up to 0.2 and
   returns 1 (ends) once it has been culled. Its place moves by its velocity; its MIDI sound is kept */
Sint32 boss2_part_track(void *work)
{
    Boss2Part *w = work;
    Boss2PartTrack *e = w->track;
    Uint8 *pw = work;

    if ((Uint32)e->frame == (Uint32)e->total - 30) {
        w->mflags = 0;
        w->frame = 0.0f;
        w->motion = 1;
    }
    if (e->frame == e->total) {
        w->midi_port = snd_midi_play(&w->place, 0x108);
        lbeam_make_half((pw[0x2A] & 1) ? 0x11 : 0x22, (Sint32)w, (Sint32)&w->place,
                        (Sint32)(pw + 0x20), (Sint32)&w->unk_6b);
    }
    if (e->frame == e->total + 60) {
        w->shot_port = snd_shot_play(&w->place, 0x118);
    }
    if (e->frame == e->fade_at) {
        snd_shot_fade(w->shot_port, 120);
        w->shot_port = -1;
        w->mflags = 2;
        w->unk_6b = 0x80;
    }
    e->frame = e->frame + 1;
    if (w->phase == 0) {
        if (e->hold0 < e->timer) {
            e->timer = 0;
            w->phase = w->phase + 1;
        }
    } else if (w->phase == 1) {
        w->p.vel.x = w->p.vel.x * 0.95f;
        if (e->hold1 < e->timer) {
            e->timer = 0;
            w->phase = w->phase + 1;
        }
    } else if (w->phase == 2) {
        if (w->p.vel.y < 0.2f) {
            w->p.vel.y = w->p.vel.y + 0.01f;
        }
        if (w->p.culled != 0) {
            return 1;
        }
    }
    e->timer = e->timer + 1;
    w->p.pos.x = w->p.pos.x + w->p.vel.x;
    w->p.pos.y = w->p.pos.y + w->p.vel.y;
    w->midi_port = snd_midi_playing(w->midi_port, 0x108);
    return 0;
}
