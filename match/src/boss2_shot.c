/* boss2_shot.c: the second boss's spiral shots. boss2_shot_make makes a shot with a model from the spec (the
   shot_model_make with 0x28 extra), its block set (the place it starts at, the spec's target, the time) and two
   spirals (spiral_make, from the spec's flag: an angle and a spin each way). boss2_shot_update runs its three phases:
   0 curves from its start to the target by njCos of its curve angle; 1 turns its angle to aim at the ship (aim_angle)
   and runs on until its time is past 0x6A4; 2 flies on at its velocity (sideways speed up to 0.25), ending (returns 1)
   once it is 45 past the field's side. Its sounds: a one-shot and a MIDI sound, both at its snd_pos. */
#include "sdk.h"
#include "task.h"
#include "sound.h"
#include "shot.h"
#include "aim.h"
#include "body.h"
#include "shot_model.h"
#include "spiral.h"
#include "boss2_shot.h"

/* 8C0A9F44: the shot's update (its step, from the shot_model task): the phases above; returns 1 when the shot has
   flown off the field's side */
Sint32 boss2_shot_update(void *work)
{
    Boss2Shot *w = work;
    Boss2ShotBlock *e = w->blk;
    Float t, omt;
    Sint32 d;

    if (e->state == 0) {
        if (e->frame > 96) {
            w->flag_6d = 0;
            lbeam_make(0.75f, 0, (((Uint8 *)w)[0x2A] & 1) ? 0x11 : 0x22, (Sint32)w, (Sint32)&w->snd_pos,
                       (Sint32)&w->p.rot_y, (Sint32)&w->flag_6d, 60);
            w->midi_port = snd_midi_play(&w->snd_pos, 0x109);
            e->state = e->state + 1;
        }
    } else if (e->state == 1) {
        if (e->frame == 0x9C) {
            w->shot_port = snd_shot_play(&w->snd_pos, 0x119);
        }
        if (w->phase > 1) {
            if (w->shot_port != -1) {
                snd_shot_fade(w->shot_port, 120);
                w->shot_port = -1;
            }
            w->flag_6d = 0x80;
            e->state = e->state + 1;
        }
    }
    w->midi_port = snd_midi_playing(w->midi_port, 0x109);
    if (w->phase == 0) {
        e->curve = e->curve + 0x100;
        if (e->curve <= 0x8000) {
            t = njCos(e->curve) * 0.5f + 0.5f;
            omt = 1.0f - t;
            w->p.pos.y = e->start.y * t + e->target.y * omt;
            w->p.pos.x = *(Float *)w->spec * t + e->target.x * omt;
            w->p.pos.z = e->target.z * omt + *(Float *)((Uint8 *)w->spec + 8) * t;
        } else if (e->state == 1) {
            w->p.pos = e->target;
            w->phase = w->phase + 1;
        }
    } else if (w->phase == 1) {
        d = angle_diff(w->p.rot_y, aim_angle(2, &w->p.pos.x));
        if (d > 0) {
            if (e->vang > -0x30) {
                e->vang = e->vang - 2;
            }
        } else if (e->vang < 0x30) {
            e->vang = e->vang + 2;
        }
        if (e->life > 0x6A4) {
            w->phase = w->phase + 1;
        }
    } else if (w->phase == 2) {
        if (w->p.pos.x <= 0.0f) {
            if (w->p.pos.x < -45.0f) {
                return 1;
            }
            if (-0.25f < w->p.vel.x) {
                w->p.vel.x = w->p.vel.x - 0.01f;
            }
        } else {
            if (45.0f < w->p.pos.x) {
                return 1;
            }
            if (w->p.vel.x < 0.25f) {
                w->p.vel.x = w->p.vel.x + 0.01f;
            }
        }
    }
    w->p.rot_y = w->p.rot_y + e->vang;
    w->p.pos.x = w->p.pos.x + w->p.vel.x;
    w->p.pos.y = w->p.pos.y + w->p.vel.y;
    w->p.pos.z = w->p.pos.z + w->p.vel.z;
    e->frame = e->frame + 1;
    e->life = e->life + 1;
    return 0;
}

/* 8C0AA244: makes a shot (its update boss2_shot_update, from shot_model_make with 0x28 extra) from the spec: its
   block (state 0, frame 0, its start at the shot's place, its target at the spec's +0x18..+0x20, its life the time),
   and two spirals whose angle and spin depend on the spec's flag (+0x38): flag 0 (0x2000 and 0x40 and 0xA000), else
   (-0x2000, 0 and 0xFFFF6000); returns the shot (0 when there is no room) */
Boss2Shot *boss2_shot_make(Sint32 *spec, Sint16 time)
{
    Uint8 *s = (Uint8 *)spec;
    Boss2Shot *w = (Boss2Shot *)shot_model_make((Uint8 *)spec, 0x28);
    Boss2ShotBlock *e;
    Uint8 flag;

    if (w == 0) {
        return 0;
    }
    w->step = boss2_shot_update;
    e = w->blk;
    e->frame = 0;
    e->state = 0;
    e->vang = 0;
    e->curve = 0;
    e->life = time;
    flag = s[0x38];
    spiral_make(flag, (Uint8 *)w, flag ? -0x2000 : 0x2000, flag ? 0 : 0x40);
    spiral_make(flag, (Uint8 *)w, flag ? (Sint32)0xFFFF6000 : 0xA000, flag ? 0 : 0x40);
    e->start = w->p.pos;
    e->target.x = *(Float *)(s + 0x18);
    e->target.y = *(Float *)(s + 0x1C);
    e->target.z = *(Float *)(s + 0x20);
    w->p.vel.x = 0.0f;
    w->p.vel.y = 0.0f;
    w->p.vel.z = 0.0f;
    return w;
}
