/* wave_fx.c: a wave: a ring of quads (count segments) whose radii grow and shrink; wave_build makes its vertices
   from the radii and the angle, wave_update moves them (the radii, the scale, the alpha after its duration) and
   rebuilds them, wave_draw draws them as a 3D texture. The vertices are freed when the wave ends (wave_end). */
#include "sdk.h"
#include "task.h"
#include "sprite.h"
#include "game.h"
#include "script.h"
#include "wave_fx.h"

/* 8C08CA94: the wave ends: its vertices are freed (task_end frees its work's +0x64 with syFree) */
void wave_end(void *work)
{
    Wave *w = work;

    syFree(w->verts);
}

/* 8C08C7C4: the wave's vertices: the outer corner (radius r2, +0x4C) and the inner (r1, +0x40) at each step of
   the angle, the u going 4.0 round, the v on the corner (+0x58); the last pair is the first again at the end
   u = 4.0; each colour is alpha << 24 | 0xFFFFFF as a float */
void wave_build(Wave *w)
{
    Sint32 angle;
    Float u;
    Float va, vb;
    Float s, c;
    Uint32 colour;
    Uint32 i;
    WaveVtx *v;

    angle = 0;
    u = 0.0f;
    colour = ((Uint32)w->alpha << 24) | 0xFFFFFF;
    if ((w->flags & 2) == 0) {
        va = 0.0f;
        vb = w->v;
    } else {
        va = w->v;
        vb = 0.0f;
    }
    v = w->verts;
    for (i = 0; i < w->count; i++) {
        s = njSin(angle);
        c = njCos(angle);
        v[0].x = s * w->r2;
        v[0].y = c * w->r2;
        v[0].z = 0.0f;
        v[0].u = u;
        v[0].v = va;
        v[0].colour = colour;
        v[1].x = s * w->r1;
        v[1].y = c * w->r1;
        v[1].z = 0.0f;
        v[1].u = u;
        v[1].v = vb;
        v[1].colour = colour;
        u = u + 4.0f / (Float)w->count;
        v += 2;
        angle += w->angle_step;
    }
    v[0] = w->verts[0];
    v[0].u = u;
    v[0].v = va;
    v[1] = w->verts[1];
    v[1].u = u;
    v[1].v = vb;
}

/* 8C08C950: the wave's update: ends when its inner radius is past its outer one, or both are 0; the alpha steps
   once its duration is passed (the wave ends when the alpha runs out); the place follows its pointer; the radii,
   the scale and the v move by their changes; then the vertices are rebuilt */
void wave_update(void *work)
{
    Wave *w = work;
    Sint32 a;

    if (w->r1 <= w->r2) {
        if (w->r1 == 0.0f && w->r2 == 0.0f) {
            task_end(w);
            return;
        }
        if (w->duration < w->age) {
            a = (Sint32)(Sint8)w->step;
            if (a < 0) {
                if (w->alpha <= -a) {
                    task_end(w);
                    return;
                }
                w->alpha += (Uint8)(Sint8)w->step;
            } else if (w->alpha < 0xFF - a) {
                w->alpha += (Uint8)(Sint8)w->step;
            } else {
                w->alpha = 0xFF;
            }
        }
        if ((w->flags & 1) != 0) {
            w->pos[0] = w->pos_ptr[0];
            w->pos[1] = w->pos_ptr[1];
            w->pos[2] = w->pos_ptr[2];
        }
        w->r1 += w->dr1;
        if (w->dr1 < 0.0f && w->r1 < 0.0f) {
            w->r1 = 0.0f;
        }
        w->r2 += w->dr2;
        if (w->dr2 < 0.0f && w->r2 < 0.0f) {
            w->r2 = 0.0f;
        }
        if (w->v < 1.0f) {
            w->v += w->dv;
            if (w->v > 1.0f) {
                w->v = 1.0f;
            }
        }
        wave_build(w);
        w->scale[0] = w->scale[0] * w->factor[0];
        w->scale[1] = w->scale[1] * w->factor[1];
        w->age++;
    } else {
        task_end(w);
    }
}

/* 8C08C6C0: the wave's draw: its matrix (the place, or the place through the camera's distance, its rotations
   and scale) and its 3D texture (sprite flags rot, the vertices) */
void wave_draw(void *work)
{
    Wave *w = work;

    njPushMatrixEx();
    if ((w->flags & 4) == 0) {
        njTranslate(0, w->pos[0], w->pos[1], w->pos[2] - (Float)DAT_8c1e7e90->dist);
        njRotateX(0, w->rot[0]);
        njRotateY(0, w->rot[1]);
        njRotateZ(0, w->rot[2]);
    } else {
        njTranslateEx((NJS_VECTOR *)w->pos);
        njRotateY(0, w->rot[1]);
        njRotateX(0, w->rot[0]);
        njRotateZ(0, w->rot[2]);
    }
    njScaleEx((NJS_VECTOR *)w->scale);
    draw_blend(w->sprite);
    sprite_tex(w->sprite, 0x10F00);
    njTextureClampMode(0);
    njDrawTexture3DExStart(1);
    njDrawTexture3DExSetData((NJS_TEXTURE_VTX *)w->verts, w->vtx_count);
    njDrawTexture3DExEnd();
    njPopMatrixEx();
}

/* 8C08CAA0: a wave from spec, count segments (task wave_update, draw wave_draw, list 4, work 0x68): its vertices
   syMalloc'd ((2 count + 2) of 0x18 bytes; freed by wave_end, its end routine); 0 when there is no memory */
Wave *wave_create(WaveSpec *spec, Uint8 count)
{
    WaveVtx *verts;
    Wave *w;

    verts = (WaveVtx *)syMalloc((count * 2 + 2) * 0x18);
    if (verts == 0) {
        return 0;
    }
    w = task_create(wave_update, wave_draw, 0x68, 4);
    if (w == 0) {
        syFree(verts);
        return 0;
    }
    ((Task *)w - 1)->end = wave_end;
    w->flags = spec->flags;
    w->pos_ptr = (w->flags & 1) != 0 ? spec->pos : 0;
    w->verts = verts;
    w->sprite = spec->sprite;
    w->count = count;
    w->vtx_count = count * 2 + 2;
    w->angle_step = 0x10000 / (Sint32)count;
    w->pos[0] = spec->pos[0];
    w->pos[1] = spec->pos[1];
    w->pos[2] = spec->pos[2];
    w->rot[0] = spec->rot[0];
    w->rot[1] = spec->rot[1];
    w->rot[2] = spec->rot[2];
    w->scale[0] = spec->scale[0];
    w->scale[1] = spec->scale[1];
    w->unk_34 = 0.0f;
    w->factor[0] = spec->factor[0];
    w->factor[1] = spec->factor[1];
    *(Uint32 *)&w->r1 = spec->r1;
    *(Uint32 *)&w->dr1 = spec->dr1;
    *(Uint32 *)&w->r2 = spec->r2;
    *(Uint32 *)&w->dr2 = spec->dr2;
    *(Uint32 *)&w->v = spec->v;
    *(Uint32 *)&w->dv = spec->dv;
    w->alpha = spec->alpha;
    w->step = (Sint8)spec->step;
    w->duration = spec->duration;
    w->age = 0;
    wave_build(w);
    return w;
}

/* 8C08CC78: a wave spawned from a few numbers: its place pos (followed when flags & 0x80), its angles rot (0,0,0
   when null), its scale (scale both ways) and factor (factor both ways), its inner radius 0 growing 0.08 radius a
   frame, its outer radius radius growing 0.05 radius a frame, the texture's v 0.5 growing 0.03 a frame, alpha 0xFF
   with step -15 from frame 15, sprite flags 0x1800000 | (flags & 0x3F) << 16; count segments */
void wave_spawn(Uint8 flags, Float *pos, Sint32 *rot, Uint8 count, Float scale, Float factor, Float radius)
{
    WaveSpec spec;
    Sint32 zero[3];
    Float sc[2];
    Float fc[2];

    sc[1] = scale;
    sc[0] = scale;
    fc[1] = factor;
    fc[0] = factor;
    zero[2] = 0;
    zero[1] = 0;
    zero[0] = 0;
    spec.pos = pos;
    spec.rot = rot != 0 ? rot : zero;
    spec.scale = sc;
    spec.factor = fc;
    *(Float *)&spec.r1 = 0.0f;
    *(Float *)&spec.dr1 = radius * 0.08f;
    *(Float *)&spec.r2 = radius;
    *(Float *)&spec.dr2 = radius * 0.05f;
    *(Float *)&spec.v = 0.5f;
    *(Float *)&spec.dv = 0.03f;
    spec.sprite = (Uint32)(flags & 0x3F) << 16 | 0x1800000;
    spec.flags = (flags & 0x80) != 0;
    spec.step = 0xFFF1;
    spec.alpha = 0xFF;
    spec.duration = 15;
    wave_create(&spec, count);
}
