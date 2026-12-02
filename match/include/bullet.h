/* bullet.h: the enemies' bullets (match/src/bullet.c): a bullet's task (list 4, or 0 with flag 0x10), its work and
   the routines that make bullets in a ring or a burst. */
#ifndef BULLET_H
#define BULLET_H

#include "sdk.h"
#include "track.h"

/* a bullet's work: 0x48 bytes, after the task header (bullet_create, 8C08B5FC) */
typedef struct Bullet {
    Uint8 life;                     /* +0x00: 0xFF at creation; down by 10 a frame in phase 1 */
    Uint8 frames;                   /* +0x01: frames flown (starts at 4 with flag 0x20) */
    Uint8 phase;                    /* +0x02: 0 starts (3 frames), 1 flies, 2 fades out (glow down to 0x25, then ends) */
    Uint8 ex;                       /* +0x03: 1 when the create flags have 0x10: drawn at its own place (njTranslateEx) */
    Uint8 fade_out;                 /* +0x04: 1 when the create flags have 0x80: it goes on to phase 2 instead of ending */
    Uint8 glow;                     /* +0x05: 0 at creation; up by 0x1E a frame in phase 1 (fade_out); the draw's colour */
    Uint8 colour[2];                /* +0x06: two colour bytes, 0xFF at creation, down in turn while glow is not 0 */
    NJS_POINT3 pos;                 /* +0x08: where it is */
    Float dz;                       /* +0x14: create's first float (fr4): the draw's nearer distance (sprite_draw_here_nearer) */
    NJS_POINT3 vel;                 /* +0x18: its speed; each frame added to pos, and multiplied by drag in phase < 2 */
    Float drag;                     /* +0x24: the factor its speed is multiplied by (create's second float, fr5) */
    Float size_x, size_y;           /* +0x28: the sprite's size, up 0.5% a frame */
    Sint32 angle;                   /* +0x30: an angle, up by spin each frame (the sprite's turn) */
    Sint32 spin;                   /* +0x34: the angle's rate, halved while over 0x3F */
    Sint32 angle2;                  /* +0x38: a second angle (rand16 at creation), up by spin each frame */
    Track track;                    /* +0x3C: the animation: its value (+0x40) is the sprite's number */
} Bullet;

void bullet_update(void *work);
void bullet_draw(void *work);
void *bullet_create(Uint32 flags, NJS_POINT3 *pos, NJS_POINT3 *vel, Sint32 angle, Sint32 spin, Float dz,
                    Float drag, Float size);
void bullet_ring(Uint32 flags, NJS_POINT3 *pos, NJS_POINT3 *vel, Uint8 count, Float radius, Float speed,
                 Float jitter, Float size, Float drag);
void bullet_ring_a(NJS_POINT3 *pos, NJS_POINT3 *vel, Uint8 count, Float radius, Float speed, Float jitter);
void bullet_ring_fade(NJS_POINT3 *pos, NJS_POINT3 *vel, Uint8 count, Float radius, Float speed, Float jitter);
void bullet_burst_a(NJS_POINT3 *pos, NJS_POINT3 *vel);
void bullet_burst_b(NJS_POINT3 *pos, NJS_POINT3 *vel, Uint8 count, Float a, Float size);
#endif
