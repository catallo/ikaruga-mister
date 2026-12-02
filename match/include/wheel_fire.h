/* wheel_fire.h: the boss wheel's orbs and shots (match/src/wheel_fire.c). The wheel (boss_wheel.c, its update 8C0BA398)
   is the parent of each: a shot is a part (part_b or part_c, part.h) at a radius from the parent's place, at an angle, with
   its track (ShotTrack, the room after the part's work) and its step. Three kinds: an aimed shot (wheel_aim_make, a part_b
   that fires a wisp at its frame when it is 225 from the ship), a spinning shot (wheel_spin_fire, a part_c) and a wobbling
   shot (wheel_wobble_fire, a part_c that swings about its place and then goes on). The wheel's orbs (wheel_orb_make) are
   tasks of their own, each a Part with a hit object. */
#ifndef WHEEL_FIRE_H
#define WHEEL_FIRE_H

#include "sdk.h"
#include "part.h"

/* a parent: the wheel. Its place (x, y) at +0x2C is the origin of its shots */
typedef struct ShotParent {
    Uint8 unk_00[0x2C];
    NJS_POINT3 pos;                 /* +0x2C: its place (x and y; the shots are in the x-y plane) */
} ShotParent;

/* a shot's track: the 0x28 bytes after its part's work (the part's extra) */
typedef struct ShotTrack {
    ShotParent *parent;             /* +0x00 */
    Uint16 timer;                   /* +0x04: frames flown (aimed shots: fires when it is fire_at) */
    Uint16 fire_at;                 /* +0x06: the frame an aimed shot fires at */
    Uint8 side;                     /* +0x08: the wobbling shot's side (0 or 1: the sign of its swing) */
    Uint8 unk_09[3];
    Float home;                     /* +0x0C: the wobbling shot's centre, its radius at the making */
    Sint32 amp;                     /* +0x10: the wobbling shot's amplitude (its speed at the making) */
    Sint32 phase;                   /* +0x14: the wobbling shot's phase (up by 0x200 a frame while swinging) */
    Float radius;                   /* +0x18: its distance from the parent: x = parent x + radius * sin(angle) */
    Sint32 angle;                   /* +0x1C: its angle (up by speed a frame) */
    Sint32 speed;                   /* +0x20: the angle's step a frame (negative: the other way) */
    Sint32 travel;                  /* +0x24: the sum of the speeds' sizes: past 0x8000 and out of the box it ends */
} ShotTrack;

/* a wheel's orb: a task (list 3, work 0x88, update 8C0BB7A4, draw 8C0BB648): a Part (its hit object of team 0x35 or
   0x36) with its colour and its scale */
typedef struct WheelOrb {
    Part p;                         /* +0x00 */
    ShotParent *parent;             /* +0x68: the wheel */
    Uint8 colour;                   /* +0x6C: the colour: one of three bytes, by DAT_8c174e18 */
    Uint8 unk_6d;                   /* +0x6D: 0 */
    Uint8 scale;                    /* +0x6E: the orb's n times its colour */
    Uint8 unk_6f;                   /* +0x6F: 0 */
    Uint8 unk_70[0x0C];
    Sint32 unk_7c;                  /* +0x7C: 0 */
    Float radius;                   /* +0x80: 7.5 */
    Sint32 angle;                   /* +0x84: the angle the orb starts at (the caller's) */
} WheelOrb;

void wheel_orb_make(ShotParent *parent, Uint8 side, Sint32 angle, Sint8 n);
void wheel_place(Part *p, ShotTrack *s);
Sint32 wheel_aim_step(void *work);
void wheel_aim_make(Float r, Uint8 kind, ShotParent *parent, Sint32 angle, Sint32 speed, Uint16 fire_at);
Sint32 wheel_spin_step(void *work);
PartC *wheel_part_make(Float r, Sint32 (*step)(void *work), Uint8 kind, ShotParent *parent, Sint32 angle,
                       Sint32 speed, Uint8 flag);
void wheel_spin_fire(Uint8 kind, ShotParent *parent, Sint32 angle, Sint32 speed, Float r);
Sint32 wheel_wobble_step(void *work);
void wheel_wobble_fire(Uint8 side, Uint8 kind, ShotParent *parent, Sint32 angle, Sint32 speed, Float r);

#endif
