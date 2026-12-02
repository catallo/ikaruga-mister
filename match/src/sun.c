/* sun.c: the sun: a task on list 4 (work 0x2C) that is turned by the camera's angles each frame (its place by
   njCalcPointEx); its draw is a glow at the place and ten rays from the table (their places along the direction,
   their colours fading with the strength); its callback (+0x28) is run first each frame. sun_start makes it with an
   init and a step (the callback); sun_start_default uses sun_init and sun_step. */
#include "sdk.h"
#include "task.h"
#include "sprite.h"
#include "camera.h"
#include "light.h"
#include "sun.h"

extern Sint32 g_frame_run;                             /* 8C174E04: frames of tasks run by game_frame */
extern NJS_POINT3 DAT_8c0e729c;                        /* 8C0E729C: the point the sun's place is found from */
extern Uint8 DAT_8c0e71d4[];                           /* 8C0E71D4: the ten rays (SunRay) */
extern Sint32 __l_divs(Sint32 a, Sint32 b);            /* the compiler's signed divide */

/* 8C09E5BC: the sun's update: its callback (if any), then its place: the place of a point at the distance, turned by
   the camera's angles and its own; the direction from the view is -x, -y (halved) and z + 1; its length is the root
   of the squares of the three before halving */
void sun_update(void *work)
{
    Sun *s = work;
    StageCamWork *cam;
    Float sum;

    if (s->callback != 0) {
        s->callback(s);
    }
    cam = DAT_8c1e7e90;
    njPushMatrixEx();
    njRotateZ(0, -cam->ang[2]);
    njRotateY(0, -cam->ang[3]);
    njRotateX(0, -cam->ang[0]);
    njRotateY(0, -cam->ang[1]);
    njRotateY(0, s->ang_y);
    njRotateX(0, s->ang_x);
    njCalcPointEx(&DAT_8c0e729c, (NJS_POINT3 *)s->pos);
    njPopMatrixEx();
    s->dx = -s->pos[0];
    s->dy = -s->pos[1];
    s->dz = s->pos[2] + 1.0f;
    sum = s->dx * s->dx + s->dy * s->dy + s->dz * s->dz;
    s->len = njSqrt(sum);
    s->dx = s->dx * 0.5f;
    s->dy = s->dy * 0.5f;
}

/* 8C09E3B8: the sun's draw, while its length is under 0.6: the glow at the place (10000 times the place, its
   colour's top byte set to 0x7F), then ten rays: each at its table's scale along the direction, its colour from the
   table and the strength (the strength up by a quarter on odd frames), its size by the length */
void sun_draw(void *work)
{
    Sun *s = work;
    SunRay *ray;
    Float t, k, fs[2];
    Sint32 i;
    Sint32 dim;
    Uint32 bright;

    njPushMatrixEx();
    if (s->len < 0.6f) {
        njUnitMatrix(0);
        njRotateZ(0, 0xFFFFC000);
        njTranslate(0, s->pos[0] * 10000.0f, s->pos[1] * 10000.0f, s->pos[2] * 10000.0f);
        ((Uint8 *)&draw_color_a)[3] = 0x7F;
        sprite_draw_here_nearer(8000.0f, 0x21890100, 0x10900, 0, 0);
        t = s->len;
        k = 1.6f - t;
        if (t < 0.4f) {
            dim = (Sint8)s->strength;
        } else {
            dim = (Sint32)((Float)__l_divs((Sint32)s->strength * 10, 2) * (0.6f - t));
        }
        if ((g_frame_run & 1) != 0) {
            dim = (dim & 0xFF) - ((dim & 0xFF) >> 2);
        }
        bright = (Uint32)((dim & 0xFF) >> 3);
        for (i = 0; i < 10; i = i + 1) {
            ray = (SunRay *)(DAT_8c0e71d4 + 0x14 * i);
            fs[0] = ray->v[0] * k;
            fs[1] = ray->v[1] * k;
            njPushMatrixEx();
            njTranslate(0, s->dx * ray->k, s->dy * ray->k, s->dz * ray->k);
            draw_color_b = (Uint32)ray->r << 16 | bright << 24 | (Uint32)ray->g << 8 | ray->b;
            sprite_draw_here_z(1.0017f, (Uint32)ray->flag << 16 | 0x11800002, ray->id, (NJS_POINT2 *)fs, 0);
            njPopMatrixEx();
        }
    }
    njPopMatrixEx();
}

/* 8C09E710: the sun's init (the callback of sun_start_default): its angles, 0xF680 and 0xA180 */
void sun_init(void *work)
{
    Sun *s = work;

    s->ang_x = 0xF680;
    s->ang_y = 0xA180;
}

/* 8C09E728: the sun's step: its timer up by one; at 190 its strength is 1; from 176 to 300 it falls by 16 a frame
   to 0; from 191 it rises by 16 a frame to 255; past 300 it ends */
void sun_step(void *work)
{
    Sun *s = work;
    Uint16 t;

    s->timer = s->timer + 1;
    t = s->timer;
    if (t < 0x12D) {
        if (t < 0xBF) {
            if (t == 0xBE) {
                s->strength = 1;
            } else if (t > 0xAF) {
                if (s->strength < 0x11) {
                    s->strength = 0;
                } else {
                    s->strength = s->strength - 0x10;
                }
            }
        } else if (s->strength < 0xEF) {
            s->strength = s->strength + 0x10;
        } else {
            s->strength = 0xFF;
        }
    } else {
        task_end(s);
    }
}

/* 8C09E6C0: makes the sun (task sun_update, draw sun_draw, work 0x2C, list 4): init is run on it at once, step is its
   callback (0: none); on, strength 0xFF, timer 0 */
void sun_start(void (*init)(void *work), void (*step)(void *work))
{
    Sun *s;

    s = task_create(sun_update, sun_draw, 0x2C, 4);
    if (s != 0) {
        s->callback = step;
        s->on = 1;
        s->timer = 0;
        s->strength = 0xFF;
        if (init != 0) {
            init(s);
        }
    }
}

/* 8C09E7A0: makes the sun with sun_init and sun_step */
void sun_start_default(void)
{
    sun_start(sun_init, sun_step);
}

/* 8C09E944: sets the light to the sunset's (the angles 0xA180, 0x5700; colours 1, 1, 1 and 1 (inten 0.25 ambient)...)
   over 90 frames */
void light_sunset_fade(void)
{
    LightSet to;

    to.ax = 0xA180;
    to.ay = 0x5700;
    to.r = 1.0f;
    to.g = 1.0f;
    to.b = 1.0f;
    to.inten = 1.0f;
    to.ambient = 0.25f;
    to.mr = 1.0f;
    to.mg = 0.7f;
    to.mb = 0.6f;
    to.ar = 0.4f;
    to.ag = 0.5f;
    to.ab = 0.5f;
    light_fade_to(&to, 90);
}
