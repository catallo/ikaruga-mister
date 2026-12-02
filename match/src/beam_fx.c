/* beam_fx.c: a beam: a bar down the screen (its corners at 320 -+ width) that widens to 72 and then narrows with
   a sine, two sprites on it and glides that raise its alpha at the end (beam_update, beam_draw); spin_draw is a
   sprite turning at a place in the scene. */
#include "sdk.h"
#include "task.h"
#include "sprite.h"
#include "sprite2d.h"
#include "sound.h"
#include "glide_fx.h"
#include "beam_fx.h"

extern Sint32 g_frame_run;                       /* game.h */
extern Float rand_f(void);                       /* 8C07954C: -1 to 1 */

/* 8C08D53C: a beam (task beam_update, draw beam_draw, list 5, work 0x6C), and the sound (and sound 0xF) for it */
void beam_create(Uint32 sound)
{
    Beam *b;

    b = task_create(beam_update, beam_draw, 0x6C, 5);
    if (b != 0) {
        b->alpha = 0;
        b->frames = 0;
        b->width = 0.0f;
        b->colour = 0;
        b->dx = 0.0f;
        b->vtx[0].y = 0.0f;
        b->vtx[0].z = 1.0010000467300415f;
        b->vtx[1].y = 0.0f;
        b->vtx[1].z = 1.0010000467300415f;
        b->vtx[2].y = 480.0f;
        b->vtx[2].z = 1.0010000467300415f;
        b->vtx[3].y = 480.0f;
        b->vtx[3].z = 1.0010000467300415f;
        b->angle = 0;
        b->x = 320.0f;
        b->y = 240.0f;
        b->depth = 1.0017000436782837f;
        b->sx = 1.0f;
        b->sy = 1.0f;
        b->colour = 0;
    }
    snd_midi_play(0, sound);
    snd_midi_play(0, 0xF);
}

/* 8C08D338: the beam's update: for its first 0x20 frames, every 4th, a glide (glide_create, holder: the beam);
   the width grows to 72 by 1.6 a frame up to frame 0x131, then the beam's end (angle up 0x400) swings its
   width and alpha; its corners follow the width; its colour cycles; the two sprites' offsets are drawn at random
   every other frame; it ends when its angle passes 0x3FFF */
void beam_update(void *work)
{
    Beam *b = work;
    Float values[5];
    Sint32 iVar2;

    if (b->frames < 0x20 && (b->frames & 3) == 0) {
        values[0] = 320.0f;
        values[1] = 240.0f;
        values[2] = 1.0017000436782837f;
        values[3] = 2.5f;
        values[4] = 2.5f;
        glide_create((Uint8 *)b, values);
    }
    if (b->frames < 0x131) {
        if (b->width < 72.0f) {
            b->width += 1.6f;
            if (b->width >= 72.0f) {
                b->width = 72.0f;
            }
        }
    } else {
        b->angle += 0x400;
        if (b->angle > 0x3FFF) {
            task_end(b);
            return;
        }
        if (b->dx <= 0.0f) {
            iVar2 = -1;
        } else {
            iVar2 = 1;
        }
        b->dx = (b->dx + (Float)iVar2) * -1.625f;
        b->sx = njSin(b->angle) * 8.0f + 1.0f;
        b->sy = 1.0f - njSin(b->angle);
        if (b->alpha < 0x15) {
            b->alpha = 0;
        } else {
            b->alpha -= 0x14;
        }
        b->width = b->sy * 64.0f;
    }
    if (b->frames > 0x10) {
        b->colour++;
        if (b->colour > 0x9F) {
            b->colour = 0;
        }
    }
    if ((b->frames & 1) == 0) {
        b->dx2 = rand_f();
        b->dy2 = rand_f();
    }
    b->vtx[0].x = 320.0f - b->width;
    b->vtx[1].x = b->width + 320.0f;
    b->vtx[2].x = 320.0f - b->width;
    b->vtx[3].x = b->width + 320.0f;
    {
        Uint8 c = b->colour;
        Uint32 col;

        if (c > 0x50) {
            c = 0xA0 - c;
        }
        col = (Uint8)(c * 2 + 0x4F);
        col = (col << 16) | ((col >> 2) << 8) | 0xFF000000;
        b->vtx[0].colour = col;
        b->vtx[1].colour = col;
        b->vtx[2].colour = col;
        b->vtx[3].colour = col;
    }
    b->frames++;
}

/* 8C08D22C: the beam's draw: its bar as a polygon (blend 0x2000000); while its alpha is set, two sprites on it
   (0x11900 at the beam's place and 0x11901 offset by the second offset) */
void beam_draw(void *work)
{
    Beam *b = work;
    NJS_POINT3 unused;
    Float pos[5];

    draw_blend(0x2000000);
    njDrawPolygon2DExStart(1);
    njDrawPolygon2DExSetData((NJS_POLYGON_VTX *)&b->vtx[0], 4);
    njDrawPolygon2DExEnd();
    if (b->alpha != 0) {
        pos[0] = b->x + b->dx;
        pos[1] = b->y;
        pos[2] = b->depth;
        pos[3] = b->sx;
        pos[4] = b->sy;
        ((Uint8 *)&draw_color_a)[3] = b->alpha;
        sprite_draw_pos(0x24000002, 0x11900, (SpritePos *)pos, 0);
        pos[0] = -b->dx * 2.0f + b->dx2 + pos[0];
        pos[1] = pos[1] + b->dy2;
        sprite_draw_pos(0x25000002, 0x11901, (SpritePos *)pos, 0);
    }
    (void)unused;
}

/* 8C08D610: a sprite turning at a place in the scene: its matrix (unit and turned a quarter when flags bit 2),
   its place, its colour (alpha in draw_color_a) and its sprite (flags bit 1 picks the colour, g_frame_run bit 0
   the sprite) */
void spin_draw(void *work)
{
    Uint8 *p = work;
    Uint32 flags;
    Uint32 id;

    njPushMatrixEx();
    if ((p[1] & 4) != 0) {
        njUnitMatrix(0);
        njRotateZ(0, 0xFFFFC000);
    }
    njTranslateEx((NJS_VECTOR *)(p + 0x28));
    flags = (p[1] & 2) == 0 ? 0x870000 : 0x840000;
    ((Uint8 *)&draw_color_a)[3] = p[0];
    id = (g_frame_run & 1) == 0 ? 0x10A02 : 0x10900;
    sprite_draw_3d(flags | 0x21000100, id, (NJS_POINT2 *)(p + 0x34), 0);
    njPopMatrixEx();
}
