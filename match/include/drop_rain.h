/* drop_rain.h: the drops that fall from the top of the field, swaying side to side (match/src/drop_rain.c). A rain
   task (work 0x50, list 3) makes a drop (drop_fall) every 12 frames from its place (the sway's x, y 40), and the sway
   goes back and forth between -20.25 and 20.25 in steps of 6.75. */
#ifndef DROP_RAIN_H
#define DROP_RAIN_H

#include "sdk.h"

typedef struct RainFx {
    void *parent;                   /* +0x00: the task that made it (its work); 0 once that has ended */
    Uint8 end;                      /* +0x04: set when the parent has ended: the rain ends at a count of 3 */
    Uint8 dir;                      /* +0x05: the sway's direction: 1 going down, 0 up (flipped at random) */
    Uint16 tick;                    /* +0x06: the frames since the last drop */
    Uint16 period;                  /* +0x08: the frames between drops (12) */
    Uint16 n;                       /* +0x0A: the drops made */
    Float sway;                     /* +0x0C: the sway's place: the x of the next drop */
    NJS_POINT3 spawn;               /* +0x10: the next drop's place (x = sway, y 40, z 0) */
    Sint32 unk_1C;
    Sint32 unk_20;                  /* +0x20: 0x8000 */
    Sint32 unk_24;
    Float unk_28;
    Float unk_2C;                   /* +0x2C: -0.5 */
    Float unk_30;
    Uint8 unk_34[0x14];
    Uint8 phase;                    /* +0x48: 0 for the first three drops of every six, else 1 */
    Uint8 unk_49[7];
} RainFx;

typedef struct DropSeq {
    Uint8 state;                    /* +0x00: 0 waiting for a watch slot, 1 a pause, 2 the drops are made, 3 done */
    Uint8 wait;                     /* +0x01: the frames of the pause (30) */
    Uint16 frames;                  /* +0x02: the frames since it began (it ends at 1151) */
} DropSeq;

void drop_rain_update(void *work);                              /* 8C0ADE70 */
void *drop_rain_make(void *parent);                             /* 8C0ADF98 */
void drop_seq_update(void *work);                               /* 8C0AE020 */
DropSeq *drop_seq_make(void);                                   /* 8C0AE0B4 */

#endif
