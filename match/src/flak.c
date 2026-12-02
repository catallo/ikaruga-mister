/* flak.c: the flak: a task on list 4 (work 0x3C, made by flak_make; update flak_update, draw flak_draw) that is
   the model of a piece on a ship's side: drawn at its place with its angle, turned about the ship (flak_place each
   frame, from its parent's place and angle), and sends off sparks and pieces (piece_spawn) from its point, until
   its place has come down to -37.5 */
#include "sdk.h"
#include "task.h"
#include "ikmath.h"
#include "script.h"
#include "model.h"
#include "piece_fx.h"
#include "debris.h"

extern NJS_POINT3 DAT_8c0e85fc;                       /* 8C0E85FC: the point the spin starts from */
extern Uint32 DAT_8c0e8608[];                       /* 8C0E8608: the flak kinds, 4 words each (16 bytes) */

/* 8C0A693C: the flak's draw: its place (+0x24 to +0x2C, less the camera's distance) and its angle about the
   ship (+0x20) are set, and its model (+8) is drawn */
void flak_draw(void *work)
{
    Uint8 *w = work;

    njPushMatrixEx();
    njTranslate(0, *(Float *)(w + 0x24), *(Float *)(w + 0x28),
                *(Float *)(w + 0x2C) - (Float)DAT_8c1e7e90->dist);
    njRotateX(0, 0x4000);
    njRotateY(0, *(Sint32 *)(w + 0x20));
    model_draw(*(Uint32 *)(w + 8), 0x30004);
    njPopMatrixEx();
}

/* 8C0A69B8: the flak's place: its parent's place (+4, +8 of the parent at +0xC) and angle (+0x20 of the parent) are
   set in a matrix, and the flak's point (+0x10) is taken from it, then its angle is its parent's plus its own
   turn (+0x1C) and its place (+0x24) and point (+0x30) are taken from a second matrix turned about Z */
void flak_place(void *work)
{
    Uint8 *w = work;
    Uint8 *p = *(Uint8 **)(w + 0xC);

    njPushMatrixEx();
    njTranslate(0, *(Float *)(p + 4), *(Float *)(p + 8), 0.0f);
    njRotateX(0, 0x4000);
    njRotateY(0, *(Sint32 *)(p + 0x20));
    njCalcPointEx((NJS_POINT3 *)(w + 0x10), (NJS_POINT3 *)(w + 0x24));
    njPopMatrixEx();
    *(Sint32 *)(w + 0x20) = *(Sint32 *)(*(Uint8 **)(w + 0xC) + 0x20);
    *(Sint32 *)(w + 0x20) = *(Sint32 *)(w + 0x20) + *(Sint32 *)(w + 0x1C);
    njPushMatrixEx();
    njTranslateEx((NJS_POINT3 *)(w + 0x24));
    njRotateZ(0, *(Sint32 *)(w + 0x20));
    njCalcPointEx(&DAT_8c0e85fc, (NJS_POINT3 *)(w + 0x30));
    njPopMatrixEx();
}

/* 8C0A6A5C: the flak's update: when its parent's task has ended it ends too (task_end); else it is placed
   (flak_place), its frame counter goes up, and while its mask (+4) does not match the frame and its place's height
   (+0x34) is above -37.5 it sends out a debris and a piece from its point: the debris (flags 0x11, or 0x22 when it
   is set) at its place, and a piece of the parent's kind (flags 7, or 4) with speed 0.25 and size 10 */
void flak_update(void *work)
{
    Uint8 *w = work;
    Uint16 frame;
    NJS_POINT3 pt;

    if (((Uint8 *)*(void **)(w + 0xC))[-0x17] == 0) {
        flak_place(w);
        frame = *(Uint16 *)(w + 2);
        *(Uint16 *)(w + 2) = frame + 1;
        if ((frame & *(Uint16 *)(w + 4)) == 0 && *(Float *)(w + 0x34) > -37.5f) {
            njPushMatrixEx();
            njUnitMatrix(0);
            polar_point(0.25f, *(Sint32 *)(w + 0x20), &pt);
            njPopMatrixEx();
            pt.x += *(Float *)(*(Uint8 **)(w + 0xC) + 0x10);
            pt.y += *(Float *)(*(Uint8 **)(w + 0xC) + 0x14);
            debris_create(*w == 0 ? 0x11 : 0x22, (NJS_POINT3 *)(w + 0x30), &pt);
            piece_spawn(*w == 0 ? 7 : 4, w, (NJS_POINT3 *)(w + 0x30), 0.25f, 10.0f);
        }
    } else {
        task_end(work);
    }
}

/* 8C0A6B54: makes a flak (task flak_update, draw flak_draw, work 0x3C, list 4) for an owner, of a kind (the table
   at 8C0E8608, 16 bytes each, its low byte): its flag (+0), its owner (+0xC), its four table words (+0x10), its
   place (flak_place); its mask (+4) is the given one, and +8 is 1 (with 0x10000 more when the flag is set) */
void flak_make(void *owner, Uint32 kind, Uint8 flag, Uint16 mask)
{
    Uint8 *w;
    Uint32 *tab;
    Sint32 i;

    w = task_create(flak_update, flak_draw, 0x3C, 4);
    if (w != 0) {
        *(void **)(w + 0xC) = owner;
        tab = (Uint32 *)((Uint8 *)DAT_8c0e8608 + (kind & 0xFF) * 16);
        w[0] = flag;
        *(Uint32 *)(w + 0x10) = tab[0];
        *(Uint32 *)(w + 0x14) = tab[1];
        *(Uint32 *)(w + 0x18) = tab[2];
        *(Uint32 *)(w + 0x1C) = tab[3];
        flak_place(w);
        *(Uint32 *)(w + 8) = 1;
        if (flag != 0) {
            *(Uint32 *)(w + 8) = *(Uint32 *)(w + 8) | 0x10000;
        }
        *(Uint16 *)(w + 2) = 0;
        *(Uint16 *)(w + 4) = mask;
    }
}
