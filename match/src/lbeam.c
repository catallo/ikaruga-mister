/* lbeam.c: the long straight beams: the probe that finds a beam's length (a task, list 4, work 0x5C: walks along
   the beam a step a frame until it meets an area, a hit or the field's edge), the two ways the length is
   found when the beam is drawn, and the beam's draw (the strip, the glow at its start, the glowing or flat end
   and the guide line) */
#include "sdk.h"
#include "task.h"
#include "camera.h"
#include "sprite.h"
#include "ikmath.h"
#include "area.h"
#include "collide.h"
#include "object.h"
#include "lbeam.h"
#include "spin_fx.h"
#include "piece_fx.h"
#include "wave_fx.h"

extern void power_add(Uint8 pl, Uint8 n);                /* 8C082D78 */
extern void player_hit_set(Uint8 pl, Float a, Float b);  /* 8C0884A8 */
extern Uint32 rand16(void);                              /* 8C079530 */
extern void sparks_burst_q(Sint32 kind, NJS_POINT3 *pos, Sint32 base, Uint32 mask, Float s0, Float s1, Float s2,
                           Float s3, Sint32 count);  /* 8C08C168 */
extern Float rand_f(void);                               /* 8C07954C: -1 to 1 */
extern void hit_list_add(Sint32 side, HitObj *o);        /* 8C08A5E4 */
extern HitPart DAT_8c0e088c[];                           /* 8C0E088C: the probe's parts */
extern Sint32 g_frame_run;                               /* 8C174E04 */
extern void *ships_q[2];                                 /* 8C1E7E88: the ships' work by player */

/* 8C092994: a probe's draw: it ends when its beam's probe count has run out (its frames past the count); while the
   beam's alpha is 0xFF it puts its hit object in side 4's hit list at its place */
void lbeam_probe_draw(void *work)
{
    LProbe *p = work;
    LBeam *b = p->beam;
    Uint8 n = b->probe;

    if (n != 0 && p->frame > (n & 0x7F)) {
        task_end(p);
    } else if (b->alpha == 0xFF) {
        njPushMatrixEx();
        njTranslate(0, p->pos.x, p->pos.y, p->pos.z - (Float)DAT_8c1e7e90->dist);
        hit_list_add(4, &p->hit);
        njPopMatrixEx();
    }
}

/* 8C092A20: a probe's update: it ends outside the field (32.5 by 42.5) or when its beam has ended; when its hit
   object has no hit points left (it was hit: the side from the hit's flag) the player gets one power, the hit's
   place is set for the ship, and the beam is told its length (the probe's) and the frame; else it looks at its place
   and the two beside it (the beam's width each way): in an area, the beam is told the length it had a step back;
   if not, it goes a step on along the beam */
void lbeam_probe_update(void *work)
{
    LProbe *p = work;
    NJS_POINT3 d;
    NJS_POINT3 q;
    NJS_POINT3 o;
    Uint8 side;

    if (p->pos.x < -32.5f || 32.5f < p->pos.x || p->pos.y < -42.5f || 42.5f < p->pos.y) {
        task_end(p);
        return;
    }
    if (((Task *)p->beam)[-1].dying != 0) {
        task_end(p);
        return;
    }
    if (p->hit.hp == 0) {
        side = (p->hit.flag & 8) != 0;
        power_add(side, 1);
        polar_point(p->step * 0.1825f, *p->beam->angle, &o);
        player_hit_set(side, o.x, o.y);
        p->beam->player = side;
        p->beam->probe = p->frame;
        p->beam->length = p->t;
        task_end(p);
        return;
    }
    q.x = p->pos.x;
    q.y = p->pos.y;
    q.z = p->pos.z;
    if (area_probe(&q.x) == 0) {
        polar_point(p->beam->scale, *p->beam->angle + 0x4000, &d);
        q.x = p->pos.x + d.x;
        q.y = p->pos.y + d.y;
        q.z = p->pos.z;
        if (area_probe(&q.x) == 0) {
            q.x = p->pos.x - d.x;
            q.y = p->pos.y - d.y;
            q.z = p->pos.z;
            if (area_probe(&q.x) == 0) {
                if (p->beam->length < p->t) {
                    p->beam->length = p->t;
                }
                p->t = p->t + p->step;
                p->frame++;
                njPushMatrixEx();
                njTranslateEx((NJS_VECTOR *)p->beam->pos);
                njRotateZ(0, *p->beam->angle);
                o.x = 0.0f;
                o.y = p->t;
                o.z = 0.0f;
                njCalcPointEx(&o, &p->pos);
                njPopMatrixEx();
                return;
            }
        }
    }
    p->beam->probe = p->frame | 0x80;
    p->beam->length = p->t - p->step;
    task_end(p);
}

/* 8C092C98: makes a beam's probe (task 8C092A20/8C092994, work 0x5C, list 4) at the beam's place, the beam's team
   and a step */
void lbeam_probe_create(Float step, LBeam *beam, Uint8 team)
{
    LProbe *p;

    p = task_create(lbeam_probe_update, lbeam_probe_draw, 0x5C, 4);
    if (p != 0) {
        p->beam = beam;
        p->pos.x = beam->pos[0];
        p->pos.y = beam->pos[1];
        p->pos.z = beam->pos[2];
        p->t = 0.0f;
        p->step = step;
        p->frame = 0;
        obj_init(&p->hit, team, 1, 1, DAT_8c0e088c, DAT_8c0e088c);
    }
}

/* 8C092D24: how long a beam is, from the place pos (x, y) in the direction ang, for the ship of player: the length is
   walked in from len by steps of 2 until the point (as the ship sees it, about its place) is farther than 5.5
   from the origin and the distance is rising, then forward by a step of 1 while the distance falls and stays
   beyond 5.5; at each turn the step is halved (and the length goes back) until it is under 0.01 */
Float lbeam_reach(Float len, Uint8 player, Angle ang, Float *pos)
{
    NJS_POINT3 p;
    NJS_POINT3 d;
    Float x, y, prev, r, step;

    x = pos[0] - *(Float *)((Uint8 *)ships_q[player] + 0x60);
    y = pos[1] - *(Float *)((Uint8 *)ships_q[player] + 0x64);
    d.x = 0.0f;
    d.z = 0.0f;
    njPushMatrixEx();
    njUnitMatrix(0);
    njTranslate(0, x, y, 0.0f);
    njRotateZ(0, ang);
    d.y = len;
    njCalcPointEx(&d, &p);
    prev = p.x * p.x + p.y * p.y;
    for (;;) {
        len = len - 2.0f;
        d.y = len;
        njCalcPointEx(&d, &p);
        r = p.x * p.x + p.y * p.y;
        if (r > 30.25f && r > prev) {
            break;
        }
        prev = r;
    }
    step = 1.0f;
    do {
        for (;;) {
            len = len + step;
            d.y = len;
            njCalcPointEx(&d, &p);
            x = p.x * p.x + p.y * p.y;
            if (!(x > 30.25f && r > x)) {
                break;
            }
            r = x;
        }
        len = len - step;
        step = step * 0.5f;
        y = step > 0.0f ? step : -step;
    } while (0.01f <= y);
    njPopMatrixEx();
    return len;
}

/* 8C092E58: the length stays as it is */
Float lbeam_reach_none(Float len, Angle ang, Float *pos)
{
    return len;
}

/* 8C092E5C: a beam's draw: the glow at its start (while glow is not 0); then, unless width is below 0, the strip
   (width by length, its texture shifted by v_off, drawn twice, a white overlay too when side bit 1 is set) with the
   guide line while fade is not 0xFF, the beam's length found anew while a probe is walking (by lbeam_reach, or by
   lbeam_reach_none once the probe has ended), a glow at the strip's start when it is wide, and a sprite at its end
   (a glowing one, or a flat one drawn if it is on the screen) */
void lbeam_draw(void *work)
{
    LBeam *l = work;
    Uint32 flags;
    Sint32 kind;
    Sint32 id;
    Angle ang;
    Float v0, v1;
    NJS_POINT2 sc;
    NJS_POINT3 pt;
    NJS_POINT3 line[2];
    NJS_POINT3 tip;
    Float w;
    Uint8 a;
    Uint8 hi, lo;

    if ((l->side & 1) == 0) {
        flags = 4;
    } else {
        flags = 7;
    }
    flags = flags << 16 | 0x1800000;
    if (l->glow != 0.0f) {
        njPushMatrixEx();
        njTranslate(0, l->pos[0], l->pos[1], l->pos[2] - (Float)DAT_8c1e7e90->dist);
        sc.x = sc.y = l->glow * 0.5f * l->scale;
        if ((g_frame_run & 1) == 0) {
            *((Uint8 *)&draw_color_a + 3) = l->alpha >> 1;
        } else {
            *((Uint8 *)&draw_color_a + 3) = l->alpha - (l->alpha >> 2);
        }
        sprite_draw_here_z(1.0004f, flags | 0x20000000, 0x10A02, &sc, 0);
        njPopMatrixEx();
    }
    if (0.0f <= l->width) {
        v0 = -l->v_off;
        v1 = l->length * 0.05f + v0;
        a = l->alpha;
        l->quad[0][0].u = v0;
        l->quad[0][0].v = 0.0f;
        l->quad[0][0].col = a << 24 | 0xFFFFFF;
        l->quad[0][1].u = v1;
        l->quad[0][1].v = 0.0f;
        l->quad[0][1].col = a << 24 | 0xFFFFFF;
        l->quad[0][2].u = v0;
        l->quad[0][2].v = -0.885f;
        l->quad[0][2].col = a << 24 | 0xFFFFFF;
        l->quad[0][3].u = v1;
        l->quad[0][3].v = -0.885f;
        l->quad[0][3].col = a << 24 | 0xFFFFFF;
        l->quad[1][0].u = v0;
        l->quad[1][0].v = 0.0f;
        l->quad[1][0].col = a << 24 | 0xFFFFFF;
        l->quad[1][1].u = v1;
        l->quad[1][1].v = 0.0f;
        l->quad[1][1].col = a << 24 | 0xFFFFFF;
        l->quad[1][2].u = v0;
        l->quad[1][2].v = -0.885f;
        l->quad[1][2].col = a << 24 | 0xFFFFFF;
        l->quad[1][3].u = v1;
        l->quad[1][3].v = -0.885f;
        l->quad[1][3].col = a << 24 | 0xFFFFFF;
        njPushMatrixEx();
        njTranslate(0, l->pos[0], l->pos[1], l->pos[2] - (Float)DAT_8c1e7e90->dist);
        njRotateZ(0, *l->angle);
        njGetMatrix((NJS_MATRIX *)l->matrix);
        if (l->fade != 0xFF) {
            line[0].x = 0.0f;
            line[0].y = 0.0f;
            line[0].z = -0.01f;
            line[1].x = 0.0f;
            line[1].y = 80.0f;
            line[1].z = -0.01f;
            a = l->fade;
            if (a > 0x7F) {
                a = 0xFF - a;
            }
            if (a > 100) {
                a = 100;
            }
            if ((l->side & 1) == 0) {
                hi = 0x7F;
                lo = 0x3F;
            } else {
                lo = 0x7F;
                hi = 0x3F;
            }
            draw_blend(0x1000000);
            njDrawLineExStart(1.0f, a << 24 | hi << 16 | 0x1F00 | lo, 1);
            njDrawLine3DExSetStrip(line, 2);
            njDrawLineExEnd();
        }
        if (l->probe != 0) {
            if ((l->probe & 0x80) == 0) {
                l->length = lbeam_reach(l->length, l->player, *l->angle, l->pos);
            } else {
                l->length = lbeam_reach_none(l->length, *l->angle, l->pos);
            }
        }
        if (l->width > 0.0f) {
            njPushMatrixEx();
            njScale(0, l->width, l->length, 1.0f);
            njTextureClampMode(0);
            draw_blend(0x1000000);
            if ((l->side & 1) == 0) {
                kind = 4;
            } else {
                kind = 7;
            }
            sprite_tex(kind << 16 | 0x800000, 0x10F00);
            njDrawTexture3DExStart(1);
            njDrawTexture3DExSetData(l->quad[0], 4);
            njDrawTexture3DExSetData(l->quad[1], 4);
            njDrawPolygon3DExEnd();
            if ((l->side & 2) != 0) {
                njTranslate(0, 0.0f, 0.0f, 0.001f);
                njScale(0, 0.5f, 1.0f, 1.0f);
                draw_blend(0);
                sprite_tex(0x810000, 0x10F00);
                l->quad[1][1].col = 0xFFFFFF;
                l->quad[1][0].col = 0xFFFFFF;
                l->quad[0][1].col = 0xFFFFFF;
                l->quad[0][0].col = 0xFFFFFF;
                njDrawTexture3DExStart(1);
                njDrawTexture3DExSetData(l->quad[0], 4);
                njDrawTexture3DExSetData(l->quad[1], 4);
                njDrawPolygon3DExEnd();
            }
            njPopMatrixEx();
            tip.x = 0.0f;
            tip.y = l->length;
            tip.z = 0.0f;
            *((Uint8 *)&draw_color_a + 3) = l->alpha;
            flags = flags | 0x20000000;
            if (l->width > 4.0f) {
                sc.x = l->scale * 3.0f;
                sc.y = sc.x;
                if ((g_frame_run & 1) == 0) {
                    *((Uint8 *)&draw_color_a + 3) = l->alpha >> 1;
                } else {
                    *((Uint8 *)&draw_color_a + 3) = l->alpha >> 2;
                }
                sprite_draw_here_z(1.0004f, flags, 0x10800, &sc, 0);
            }
            w = l->width;
            sc.x = (w * rand_f() * 0.125f + w) * 0.5f * l->scale;
            sc.y = sc.x;
            *((Uint8 *)&draw_color_a + 3) = l->alpha;
            sprite_draw_here_z(1.0004f, flags, 0x10900, &sc, *l->angle + 0xCCC);
            if (l->probe != 0) {
                l->mode = 2;
            }
            l->drawn = 0;
            if (l->mode == 0) {
                njTranslateEx((NJS_VECTOR *)&tip);
                njTranslate(0, l->width * 0.025f * l->scale, l->width * 0.625f * l->scale, 0.0f);
                id = 0x10D00;
                sc.x = l->width * 0.625f * l->scale;
                sc.y = sc.x * 0.75f;
                if ((g_frame_run & 1) != 0) {
                    sc.x = sc.x * -1.0f;
                }
                ang = *l->angle;
            } else {
                if (l->probe != 0 && (l->probe & 0x80) != 0) {
                    l->drawn = l->drawn + 2;
                }
                njTranslateEx((NJS_VECTOR *)&tip);
                id = ((l->anim >> 1) & 3) + 0x10604;
                sc.x = l->width * ((l->anim & 3) * 0.015625f + 0.325f) * l->scale;
                ang = l->angle2;
                l->drawn = l->drawn + 1;
                sc.y = sc.x;
            }
            if (l->alpha < 0x80) {
                *((Uint8 *)&draw_color_a + 3) = l->alpha << 1;
            } else {
                *((Uint8 *)&draw_color_a + 3) = 0xFF;
            }
            translation_rot(&pt);
            if (-32.5f <= pt.x && pt.x <= 32.5f && -42.5f <= pt.y && pt.y <= 42.5f) {
                sprite_draw_here_z(1.0f, flags, id, &sc, ang);
                l->drawn = l->drawn + 1;
            }
        }
        njPopMatrixEx();
    }
}

/* 8C0935E4: a beam's update: it ends when its owner's task is dying; its owner's state byte 0x80 sends it to phase 2.
   While it is drawn with a glowing end (drawn not 0, alpha 0xFF, odd frames) it throws a piece (drawn 2, every 16
   anim frames) and a spark from the end. The guide line's fade goes up by 3. Phase 0, growing: the spins (a
   few, from the 2nd frame; 3 after 30 frames), the glow up by 0.125, alpha by 4; at age grow_age the beam is full: a wave
   unless flags bit 0, glow 0, width 12, alpha 0xFF, age 0, spin_stop 1, phase 1. Phase 1: the width goes down to 8
   by 0.25. Phase 2: the width goes down to 0, alpha by 8; at alpha 16 or less the beam ends. Then v_off goes up by
   0.125 (back by 1 above 1), length 0, probe 0, a probe made from phase 1 on (step 2.0), the glowing end's frame
   counter goes down, anim goes up while drawn is 2 or more (angle2 new every 8), age up */
void lbeam_update(void *work)
{
    LBeam *l = work;
    NJS_POINT3 pt;
    Float grow[2];
    Sint32 ang;
    Sint32 kind;
    Sint32 f;
    Sint32 ax, ay;

    if (((Task *)((Uint8 *)l->owner - 0x18))->dying != 0) {
        task_end(l);
        return;
    }
    if (*l->owner_state == 0x80) {
        l->phase = 2;
    }
    if (l->drawn != 0 && l->alpha == 0xFF && (g_frame_run & 1) != 0) {
        polar_point(l->length, *l->angle, &pt);
        pt.x = pt.x + l->pos[0];
        pt.y = pt.y + l->pos[1];
        if (l->drawn == 2) {
            ang = *l->angle;
            if ((l->anim & 0xF) == 0) {
                if ((l->side & 1) == 0) {
                    kind = 4;
                } else {
                    kind = 0;
                }
                if ((l->anim & 0x80) == 0) {
                    grow[0] = -2.0f;
                } else {
                    grow[0] = 2.0f;
                }
                grow[1] = 0.75f;
                piece_create(0.0f, kind, 0, &pt, grow, ang);
            }
        } else {
            ang = *l->angle + 0x8000;
        }
        if ((l->side & 1) == 0) {
            kind = 4;
        } else {
            kind = 0;
        }
        sparks_burst_q(kind, &pt, ang, 0x7FFF, 1.2f, 0.75f, 0.175f, 0.025f, 1);
    }
    if (l->fade != 0xFF) {
        l->fade = l->fade + 3;
    }
    if (l->phase == 0) {
        if (l->age != 0) {
            f = 1;
            if ((l->side & 2) != 0) {
                f = f | 2;
            }
            ax = (rand16() & 0x7FFF) - 0x4000;
            ay = (rand16() & 0x7FFF) - 0x4000;
            spin_create(f, l->glow * 3.0f, 0.025f, 0.025f, l, &l->spin_stop, l->matrix, ax, ay);
            spin_create(f, l->glow * 3.0f, 0.025f, 0.025f, l, &l->spin_stop, l->matrix, ax, ay);
            if (l->age > 30) {
                spin_create(f, l->glow * 4.0f, 0.025f, 0.025f, l, &l->spin_stop, l->matrix, 0, 0);
            }
        }
        l->glow = l->glow + 0.125f;
        l->alpha = l->alpha + 4;
        if (l->age > l->grow_age) {
            if ((l->flags & 1) == 0) {
                if ((l->side & 1) == 0) {
                    kind = 4;
                } else {
                    kind = 0;
                }
                wave_spawn(kind, (Float *)l->pos, 0, 31, 1.0f, 1.0f, 10.0f);
            }
            l->glow = 0.0f;
            l->width = 12.0f;
            l->alpha = 0xFF;
            l->age = 0;
            l->spin_stop = 1;
            l->phase = l->phase + 1;
        }
    } else if (l->phase == 1) {
        if (l->width > 8.0f) {
            l->width = l->width - 0.25f;
        }
    } else if (l->phase == 2) {
        if (l->width > 0.0f) {
            l->width = l->width - 0.25f;
        }
        if (l->alpha > 16) {
            l->alpha = l->alpha - 8;
        } else {
            task_end(l);
            return;
        }
    }
    l->v_off = l->v_off + 0.125f;
    if (l->v_off > 1.0f) {
        l->v_off = l->v_off - 1.0f;
    }
    l->length = 0.0f;
    l->probe = 0;
    if (l->phase != 0) {
        lbeam_probe_create(2.0f, l, l->side);
    }
    if (l->mode != 0) {
        l->mode = l->mode - 1;
    }
    if (l->drawn < 2) {
        l->anim = 0;
    } else {
        if ((l->anim & 7) == 0) {
            l->angle2 = rand16();
        }
        l->anim = l->anim + 1;
    }
    l->age = l->age + 1;
}
