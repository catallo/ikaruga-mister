/* spark_seq.h: the spark sequence (match/src/spark_seq.c): a task on list 3 (work 0x10) that throws out twelve
   sparks in two rows once its timer is past 15 (after its watch slot 1 is empty), and the big object whose sparks
   these are, with its flash (spark_flash_draw) and its four beam sprites. */
#ifndef SPARK_SEQ_H
#define SPARK_SEQ_H

#include "sdk.h"
#include "model.h"
#include "obj_draw.h"

/* the sequence's work (0x10 bytes) */
typedef struct SparkSeq {
    Uint16 frame;                   /* +0x00: frames run (the sequence ends when this is past its limit) */
    Uint16 limit;                   /* +0x02: the frame limit */
    Uint16 timer;                   /* +0x04: frames in state 1 (a burst after 16) */
    Uint8 state;                    /* +0x06: 0 waits for watch slot 1 to be empty, 1 counts to the burst */
    Uint8 flags;                    /* +0x07: bit 0: the side's flag; bit 6 (0 flips it for the second row); bit 7: rises 7.5 first */
    Uint8 kind;                     /* +0x08: the kind of spark (bit 1 makes the other row) */
    Uint8 unk_09[3];
    Float y;                        /* +0x0C: the height of the burst (falls 0.1 a frame) */
} SparkSeq;

/* the big object whose sparks these are (its work is made by 8C0A98F4, not here): drawn with its model, its hit
   object at +0x28, its flash (spark_flash_draw) while it lives, and its beam of four sprites while its length is over 0 */
typedef struct SparkObj {
    Uint8 done;                     /* +0x00: the model's result: 0 shows the flash and hits */
    Uint8 unk_01[3];
    NJS_POINT3 pos;                 /* +0x04: its place (z before the camera's distance) */
    Uint8 unk_10[0x10];
    Sint32 rot_y;                   /* +0x20: turned about Y */
    Sint32 rot_z;                   /* +0x24: and about Z */
    Uint8 unk_28[2];                /* +0x28: the DrawObj and the hit object start here */
    Uint8 kind;                     /* +0x2A: bit 0 picks the flash's colour bit */
    Uint8 unk_2b[0x84 - 0x2B];
    Float frame;                    /* +0x84: the model's motion frame */
    NJS_POINT3 arm[4];              /* +0x88: four places the beam's sprites are drawn at */
    Uint8 unk_b8[0x170 - 0xB8];
    Float length;                   /* +0x170: the beam's length (its sprites' scale); it draws while over 0 */
    Sint32 angle;                   /* +0x174: the first beam sprite's angle (0x4000 apart) */
    ModelNode *nodes;               /* +0x178: the model's nodes */
} SparkObj;

void spark_seq_update(void *work);
void spark_seq_make(Float y, Uint16 limit, Uint8 flags, Uint8 kind);
void spark_seq_event_make(void);                /* 8C0A93A4 */
void spark_flash_draw(Uint8 which);
void spark_obj_draw(void *work);

#endif
