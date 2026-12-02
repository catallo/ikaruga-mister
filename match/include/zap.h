/* zap.h: a zap, the bolt of light that runs up the field (match/src/zap.c). Its work (0x4C bytes) is made from a spec
   (zap_make): its place, its kind and mode, and the numbers of its lerps. Its five sparks are in zap_spark.h. */
#ifndef ZAP_H
#define ZAP_H

#include "sdk.h"

typedef struct Zap {
    Uint8 kind;                     /* +0x00: the spec's kind (0 or 1): the sparks start at -4 or 4 across (zap_make) */
    Uint8 mode;                     /* +0x01: the state routine (1, 2, 3: zap_step_1..3; 0 none) */
    Uint8 state;                    /* +0x02: the routine's state */
    Uint8 snd_a;                    /* +0x03: mode 1's shot sound, at t 0x3C00 (once: then 0) */
    Uint8 snd_b;                    /* +0x04: mode 1's start sound, at its start (0 for none) */
    Uint8 snd_c;                    /* +0x05: mode 1's music fade, at t 0x2000 (once: then 0) */
    Uint8 unk_06[2];
    Float key;                      /* +0x08: the height the start waits for (y below it); mode 3 starts its t here */
    Float to1;                      /* +0x0C: the first target of the lerp */
    Float step1;                    /* +0x10: the first lerp's step (its t up by this a frame) */
    Float to2;                      /* +0x14: the second target */
    Float step2;                    /* +0x18: the second step */
    Float unk_1c, unk_20, unk_24;   /* +0x1C .. +0x24: the spec's, not read in this file */
    Sint32 t;                       /* +0x28: the lerp's count (an angle: 0x8000 is the end) */
    Sint32 step;                    /* +0x2C: the count's step */
    Float from;                     /* +0x30: where the lerp starts */
    Float to;                       /* +0x34: where it ends */
    NJS_POINT3 pos;                 /* +0x38: its place: x across (lerped; the sparks' x is this plus their offset), y up
                                       the field (up by the frame's time a frame), z its depth */
    Float speed;                    /* +0x44: the motion's step (motion_step): 8 at mode 1's start, eased to 0 */
    Float frame;                    /* +0x48: the motion's frame */
} Zap;

void zap_update(void *work);                    /* 8C0B0D24 */
void zap_make(Float *spec);                     /* 8C0B0DC0 */
void zap_step_1(Zap *z);                        /* 8C0B0A28 */
void zap_step_2(Zap *z);                        /* 8C0B0B68 */
void zap_step_3(Zap *z);                        /* 8C0B0C94 */

#endif
