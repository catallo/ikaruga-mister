/* satellite_fx.c: a satellite of a boss part that, while its parent fires (parent +0x11), throws off homing shots:
   two kinds, alternately, every four frames, each one at the satellite's place, the first kind taking the parent's
   wave at the start. When the parent has ended, the satellite ends; when its stage event starts (start 0), it bursts
   and the parent's timer and score change. satellite_make makes one (obj_make, team 0x35 or 0x36). */
#include "sdk.h"
#include "task.h"
#include "satellite_fx.h"
#include "satellite.h"
#include "object.h"
#include "stage_bar.h"
#include "spray.h"
#include "homer.h"
#include "wave_fx.h"
#include "sound.h"

extern HitPart DAT_8c0ee848[];                                  /* 8C0EE848: the satellite's hit parts (its first bounds) */
extern HitPart DAT_8c0ee850[];                                  /* 8C0EE850: its second bounds */
extern Uint16 DAT_8c0ee840[3];                                  /* 8C0EE840: the score by the stage setting */
extern Uint8 DAT_8c174e18;                                      /* 8C174E18: the stage setting (0 to 2) */
extern void FUN_8c0ad7e4(void *work);                           /* 8C0AD7E4: the satellite's draw (not named yet) */

/* 8C0AD954: a satellite's update. Its parent ends it when the parent has ended (its dying byte). Otherwise its stage
   event (stage_bar_set) runs; when that event's start is 0 the satellite is killed: the parent loses one (+4), its
   timer (+0x30) is 60, its score (+0x24) goes up by the setting's amount, a burst of sparks (kill_fx_b) and a
   sound, and it ends. Else it moves (satellite_place) and its move is kept as the velocity; the homing shots fire
   while the parent's fire byte (+0x11) is set. */
void satellite_update(void *work)
{
    SatFx *s = work;
    Uint8 *par = (Uint8 *)s->parent;

    if (((Task *)par - 1)->dying != 0) {
        task_end(work);
        return;
    }
    stage_bar_set(s->ev_hit);
    if (*(Uint16 *)(s->ev_hit + 8) == 0) {
        Uint16 score[3];
        Uint32 *pts;

        score[0] = DAT_8c0ee840[0];
        score[1] = DAT_8c0ee840[1];
        score[2] = DAT_8c0ee840[2];
        par[4] = par[4] - 1;
        *(Uint16 *)(par + 0x30) = 60;
        pts = (Uint32 *)(par + 0x24);
        *pts = *pts + score[DAT_8c174e18];
        kill_fx_b(0, s->ev_hit, &s->pos, &s->vel, 0.75f, 25);
        snd_midi_play(&s->pos, 0x103);
        task_end(work);
        return;
    }
    s->vel.x = s->pos.x;
    s->vel.y = s->pos.y;
    s->vel.z = s->pos.z;
    satellite_place((Satellite *)work);
    s->vel.x = s->vel.x - s->pos.x;
    s->vel.y = s->vel.y - s->pos.y;
    s->vel.z = s->vel.z - s->pos.z;
    if (s->homer_a != 0 && ((Task *)s->homer_a - 1)->dying != 0) {
        s->homer_a = 0;
    }
    if (s->homer_b != 0 && ((Task *)s->homer_b - 1)->dying != 0) {
        s->homer_b = 0;
    }
    if (par[0x11] == 0) {
        return;
    }
    if (s->unk_6A == 0) {
        Uint8 flags;

        if ((((Uint8 *)s)[0x2A] & 2) == 0) {
            flags = 7;
        } else {
            flags = 4;
        }
        wave_spawn(flags | 0x80, (Float *)&s->pos, 0, 31, 1.0f, 1.0f, 4.0f);
        s->unk_6A = 1;
    }
    {
        Uint16 old = s->count;
        Uint32 team;
        NJS_POINT3 at;
        Homer *h;

        s->count = old + 1;
        if ((old & 3) == 0) {
            if ((((Uint8 *)s)[0x2A] & 1) == 0) {
                team = 0x22;
            } else {
                team = 0x11;
            }
            at = s->pos;
            at.z = 1.0003f;
            h = homer_create(1.25f, 1.5f, (Sint32)s, 8, team, &at, 0x8000, s->homer_a);
            if (s->homer_a != 0) {
                *(void **)((Uint8 *)s->homer_a + 0xA8) = h;
            }
            s->homer_a = h;
            at.z = 1.0004f;
            h = homer_create(1.25f, 0.75f, (Sint32)s, 9, team, &at, 0x8000, s->homer_b);
            if (s->homer_b != 0) {
                *(void **)((Uint8 *)s->homer_b + 0xA8) = h;
            }
            s->homer_b = h;
        }
    }
}

/* 8C0ADBF8: makes a satellite of the parent (its update satellite_update, draw 8C0AD7E4, list 3, work 0x80): its
   motion number, its side (team 0x36 when side is not 0, else 0x35: a hit object with 0xF0 hits), its velocity 0, its
   place from the parent's (satellite_place) */
void satellite_make(void *parent, Uint8 motion, Uint8 side)
{
    SatFx *s = task_create(satellite_update, FUN_8c0ad7e4, 0x80, 3);

    if (s != 0) {
        s->unk_00 = 0;
        s->unk_68 = 0;
        s->motion = motion;
        s->count = 0;
        if (side != 0) {
            obj_make(s, (HitObj *)s->ev_hit, 0x36, 0xF0, 1, (HitPart *)DAT_8c0ee848, (HitPart *)DAT_8c0ee850);
            s->team_flags = 0x30002;
        } else {
            obj_make(s, (HitObj *)s->ev_hit, 0x35, 0xF0, 1, (HitPart *)DAT_8c0ee848, (HitPart *)DAT_8c0ee850);
            s->team_flags = 0x30001;
        }
        s->vel.x = 0.0f;
        s->vel.y = 0.0f;
        s->vel.z = 0.0f;
        s->parent = parent;
        s->unk_6A = 0;
        s->homer_a = 0;
        s->homer_b = 0;
        satellite_place((Satellite *)s);
    }
}
