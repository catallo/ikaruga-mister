/* wipe_fx.h: a screen wipe (match/src/wipe_fx.c): a bar across the screen that grows from the bottom, with marks
   that light up on the ship (wipe_mark_*). Its draw is 8C08CE44 (wipe_draw). */
#ifndef WIPE_FX_H
#define WIPE_FX_H

#include "sdk.h"

/* one corner of the wipe's bar: x, y, z and a colour word (alpha << 24 | 0xFFFFFF as a float) */
typedef struct WipeVtx {
    Float x, y, z;
    Uint32 colour;                  /* +0x0C, +0x1C ... (the alpha of the wipe, a whole word) */
} WipeVtx;

/* the wipe: its work 0x5C bytes, list 4 */
typedef struct Wipe {
    Uint8 state;                    /* +0x00: 0 rises (height up 5 a frame, alpha up 5 to 200), 1 waits 0xB5 frames, 2 falls */
    Uint8 alpha;                    /* +0x01: 0 at the start; 200 when it rises */
    Uint8 flag;                     /* +0x02: set in state 1 */
    Uint8 unk_03;
    Uint16 stage;                   /* +0x04: a frame count; the marks come at 0x20, 0x28, 0x30 and 0x38 */
    Uint16 counter;                 /* +0x06: the frames of state 1 */
    Uint32 id;                      /* +0x08: the sound/sprite id the marks use (id, id+1, id+2, id+3) */
    Float height;                   /* +0x0C: the bar's height: up by 5 a frame */
    WipeVtx vtx[4];                 /* +0x10: the bar's corners: (0, 0), (640, 0) with the top two at the height */
    Float unk_50, unk_54, unk_58;   /* +0x50: 96, 240, 1.0027 (not used by the code that is known) */
} Wipe;

/* a mark: its work 0xC bytes, list 4: lights up when the ship it watches (its +0x50 is the place) is flagged */
typedef struct WipeMark {
    void *holder;                   /* +0x00: the object the mark is drawn at (its place at +0x50) */
    Uint8 state;                    /* +0x04: 0 rises (alpha 5 a frame to 200), 1 waits for the holder's flag, 2 fades */
    Uint8 alpha;                    /* +0x05 */
    Uint16 unk_06;
    Uint32 id;                      /* +0x08: the sprite */
} WipeMark;

void wipe_update(void *work);
void wipe_draw(void *work);
void wipe_create(Uint32 id);
void wipe_mark_update(void *work);
void wipe_mark_draw(void *work);
void wipe_mark_create(void *holder, Uint32 id);

#endif
