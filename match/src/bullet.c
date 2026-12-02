/* bullet.c: the enemies' bullets: a bullet's update (task on list 4, or 0 with flag 0x10) and its draw, and
   bullet_create, which makes one (its track from the table picked by the flags) */
#include "sdk.h"
#include "task.h"
#include "sprite.h"
#include "camera.h"
#include "track.h"
#include "bullet.h"
#include "piece_fx.h"
#include "wave_fx.h"

extern Sint32 g_frame_run;                               /* 8C174E04 */
extern Uint32 rand16(void);                              /* 8C079530 */
extern Float rand_f(void);                               /* 8C07954C */
extern void sparks_burst_q(Sint32 kind, NJS_POINT3 *pos, Sint32 base, Uint32 mask, Float s0, Float s1, Float s2, Float s3,
                           Sint32 n);                                  /* 8C08C168: sparks in random directions */
extern void FUN_8c07b244(Float dz, Uint32 flags, Uint32 id, NJS_POINT2 *scale, Sint32 ang);   /* 8C07B244 (sprite_draw_here_nearer,
                                                                                    dz in fr4: the bullet's dz) */
extern TrackStep *DAT_8c0e0618[4];                     /* 8C0E0618: the four tracks a bullet can have (flags & 3) */
extern Float DAT_8c0e0620[];                             /* 8C0E0620: the bullet's size over its frames */

/* 8C08B2BC: a bullet's draw: its place (njTranslateEx, or its place in front of the camera), its glow, then its
   sprite by its phase */
void bullet_draw(void *work)
{
    Bullet *b = work;
    NJS_POINT2 sc;
    Float s;

    njPushMatrixEx();
    if (b->ex == 0) {
        njTranslate(0, b->pos.x, b->pos.y, b->pos.z - (Float)DAT_8c1e7e90->dist);
    } else {
        njTranslateEx(&b->pos);
    }
    if (b->glow != 0) {
        sc.x = b->size_x * 0.75f;
        sc.y = b->size_y * 0.75f;
        draw_color_b = (Uint32)b->glow << 24 | (Uint32)b->colour[0] << 16 | (Uint32)b->colour[1] << 8 |
                       (Uint32)b->colour[1];
        FUN_8c07b244(b->dz - 0.5f, 0x108f0002, b->track.value, &sc, b->angle2);
    }
    if (b->phase == 0) {
        *((Uint8 *)&draw_color_a + 3) = b->life;
        s = DAT_8c0e0620[b->frames] * b->size_x;
        sc.x = s;
        sc.y = s;
        FUN_8c07b244(b->dz, 0x21890002, 0x10900, &sc, b->angle);
    } else if (b->phase == 1) {
        *((Uint8 *)&draw_color_a + 3) = b->life;
        FUN_8c07b244(b->dz, 0x218e0002, b->track.value, (NJS_POINT2 *)&b->size_x, b->angle);
    }
    njPopMatrixEx();
}

/* 8C08B44C: a bullet's update: phase 0 starts after 3 frames, phase 1 flies (its life counts down; a bullet with
   flag 0x80 fades out, else it ends), phase 2 fades (glow down) and ends; then its track, colours and size, its
   place and speed, and its turn */
void bullet_update(void *work)
{
    Bullet *b = work;
    Sint32 spin;

    if (b->phase == 0) {
        if (b->frames > 3) {
            b->phase = 1;
        }
    } else if (b->phase == 1) {
        if (b->frames > 0x13) {
            if (b->life < 0xB) {
                if (b->fade_out == 0) {
                    task_end(b);
                    return;
                }
                b->phase = 2;
            } else {
                spin = b->spin;
                if (spin < 1) {
                    spin = -spin;
                }
                if (spin > 0x3F) {
                    b->spin = b->spin >> 1;
                }
                b->life = b->life - 10;
                if (b->fade_out != 0 && b->glow < 0xD2) {
                    b->glow = b->glow + 0x1E;
                }
            }
        }
    } else if (b->phase == 2) {
        if (b->glow < 0x25) {
            task_end(b);
            return;
        }
        if ((g_frame_run & 1) == 0) {
            b->glow = b->glow - 4;
        } else if ((rand16() & 1) != 0) {
            b->glow = b->glow - 4;
        }
    }
    if (b->phase != 0) {
        track_step(&b->track);
        if (b->glow != 0) {
            if (b->colour[0] < 0x1D) {
                b->colour[0] = 0x10;
            } else {
                b->colour[0] = b->colour[0] - 0xC;
            }
            if (b->colour[1] < 0x21) {
                b->colour[1] = 0x10;
            } else {
                b->colour[1] = b->colour[1] - 0x10;
            }
        }
        b->size_x = b->size_x * 1.005f;
        b->size_y = b->size_x;
    }
    b->pos.x = b->pos.x + b->vel.x;
    b->pos.y = b->pos.y + b->vel.y;
    b->pos.z = b->pos.z + b->vel.z;
    if (b->phase < 2) {
        b->vel.x = b->vel.x * b->drag;
        b->vel.y = b->vel.y * b->drag;
        b->vel.z = b->vel.z * b->drag;
    }
    b->angle = b->angle + b->spin;
    b->angle2 = b->angle2 + b->spin;
    b->frames = b->frames + 1;
}

/* 8C08B5FC: makes a bullet (task list 4, or 0 with flag 0x10) at pos, moving at vel (or still, when vel is null),
   with the flags: 0x10 drawn at its own place, 0x20 starts at frame 4, 0x40 its effect (8C08C4F4), 0x80 fades out;
   the track is the table picked by flags & 3. dz (fr4) is kept at +0x14, drag (fr5) is the factor its speed is
   multiplied by each frame, size (fr6) its sprite's scale. */
void *bullet_create(Uint32 flags, NJS_POINT3 *pos, NJS_POINT3 *vel, Sint32 angle, Sint32 spin, Float dz,
                    Float drag, Float size)
{
    Bullet *b;

    b = task_create(bullet_update, bullet_draw, 0x48, (flags & 0x10) == 0 ? 4 : 0);
    if (b != 0) {
        b->ex = (flags & 0x10) != 0;
        b->pos = *pos;
        b->dz = dz;
        if (vel == 0) {
            b->vel.x = 0.0f;
            b->vel.y = 0.0f;
            b->vel.z = 0.0f;
        } else {
            b->vel = *vel;
        }
        b->drag = drag;
        b->size_x = size;
        b->size_y = size;
        b->angle = angle;
        b->spin = spin;
        track_start(&b->track, DAT_8c0e0618[flags & 3]);
        b->phase = 0;
        b->frames = (flags & 0x20) != 0 ? 4 : 0;
        b->life = 0xFF;
        b->fade_out = (flags & 0x80) != 0;
        b->glow = 0;
        b->colour[1] = 0xFF;
        b->colour[0] = 0xFF;
        b->angle2 = rand16();
        if ((flags & 0x40) != 0) {
            piece_spawn(4, b, &b->pos, b->size_x * 0.5f, 0.0f);
        }
    }
    return b;
}

/* 8C08BAF4: a ring of count bullets round pos, each at its angle (the first at a random angle, then step round):
   its place is radius (fr4) out, times a random 1 to 1.25, and its speed is speed (fr5) plus jitter (fr6) times a
   random, along its angle; its size is size (fr7) times a random 2 to 2.25, its drag fr8; vel (or 0) is added */
void bullet_ring(Uint32 flags, NJS_POINT3 *pos, NJS_POINT3 *vel, Uint8 count, Float radius, Float speed,
                 Float jitter, Float size, Float drag)
{
    Sint32 angle, step, spin;
    Uint32 i;
    Uint32 a;
    Float s, c, f, sz;
    NJS_POINT3 p, v;

    angle = rand16();
    step = 0x10000 / count;
    for (i = 0; i < count; i++) {
        s = njSin(angle);
        c = njCos(angle);
        f = rand_f() * 0.25f + 1.0f;
        p.x = pos->x + radius * f * s;
        f = rand_f() * 0.25f + 1.0f;
        p.y = pos->y + radius * f * c;
        p.z = pos->z;
        v.x = (speed + jitter * rand_f()) * s;
        v.y = (speed + jitter * rand_f()) * c;
        v.z = 0.0f;
        if (vel != 0) {
            v.x = v.x + vel->x;
            v.y = v.y + vel->y;
            v.z = vel->z + 0.0f;
        }
        sz = size * (rand_f() * 0.25f + 2.0f);
        a = rand16();
        spin = (Sint32)(rand16() & 0x1FF) - 0x100;
        bullet_create(flags, &p, &v, (Sint32)a, spin, 0.0f, drag, sz);
        angle = angle + step;
    }
}

/* 8C08BCAC: a ring of bullets (flags 2: track 2, not faded), size 1, drag 0.95 */
void bullet_ring_a(NJS_POINT3 *pos, NJS_POINT3 *vel, Uint8 count, Float radius, Float speed, Float jitter)
{
    bullet_ring(2, pos, vel, count, radius, speed, jitter, 1.0f, 0.95f);
}

/* 8C08BCC8: the same ring, its bullets fading out (flags 0x82) */
void bullet_ring_fade(NJS_POINT3 *pos, NJS_POINT3 *vel, Uint8 count, Float radius, Float speed, Float jitter)
{
    bullet_ring(0x82, pos, vel, count, radius, speed, jitter, 1.0f, 0.95f);
}

/* 8C08BCE8: a burst from pos (vel, or none): a bullet (its wave, following it, 31 segments, radius 8), a ring of 7
   bullets, then 4 times 8 sparks in random directions and 40 more sparks all round */
void bullet_burst_a(NJS_POINT3 *pos, NJS_POINT3 *vel)
{
    Sint32 angle, spin, base;
    Uint32 i;
    Float speed;
    Bullet *b;

    angle = rand16();
    spin = (Sint32)(rand16() & 0x1FF) - 0x100;
    b = bullet_create(0, pos, vel, angle, spin, 0.0f, 0.95f, 4.0f);
    wave_spawn(0x84, (Float *)&b->pos, 0, 31, 1.0f, 1.0f, 8.0f);
    bullet_ring_a(pos, vel, 7, 2.0f, 0.5f, 0.4f);
    for (i = 0; i < 4; i++) {
        speed = rand_f() * 0.75f + 2.5f;
        base = (rand16() & 0x3FFF) + 0x6000;
        sparks_burst_q(4, pos, base, 0, speed, 0.4f, 0.225f, 0.05f, 8);
    }
    sparks_burst_q(4, pos, 0x8000, 0xFFFF, 2.0f, 0.75f, 0.225f, 0.05f, 40);
}

/* 8C08BE38: a burst like bullet_burst_a, with count bullets in the ring (radius 2a, speed and jitter from a, a
   bullet of size 4 * size, a wave of scale a); its sparks' speed is a times 2.5 to 3.25 */
void bullet_burst_b(NJS_POINT3 *pos, NJS_POINT3 *vel, Uint8 count, Float a, Float size)
{
    Sint32 angle, spin, base;
    Uint32 i;
    Float k, speed;
    Bullet *b;

    angle = rand16();
    spin = (Sint32)(rand16() & 0x1FF) - 0x100;
    b = bullet_create(0, pos, vel, angle, spin, 0.0f, 0.95f, size * 4.0f);
    wave_spawn(0x84, (Float *)&b->pos, 0, 31, a, 1.0f, 8.0f);
    k = a;
    if (a < 1.0f) {
        k = 1.0f - (1.0f - a) * 0.5f;
    }
    bullet_ring_a(pos, vel, count, a * 2.0f, k * 0.5f, k * 0.35f);
    for (i = 0; i < 4; i++) {
        speed = a * (rand_f() * 0.75f + 2.5f);
        base = (rand16() & 0x3FFF) + 0x6000;
        sparks_burst_q(4, pos, base, 0, speed, 0.4f, 0.225f, 0.05f, 8);
    }
    sparks_burst_q(4, pos, 0x8000, 0xFFFF, a * 2.0f, 0.75f, 0.225f, 0.05f, 40);
}
