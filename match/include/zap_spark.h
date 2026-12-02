/* zap_spark.h: the sparks a zap throws (match/src/zap_spark.c). Each one is a task (list 1, work 0x30) that sits at its
   zap's place with its own offset across; it adds its area while it is far from the ship and was drawn, and fires a bullet and a
   sound when it comes near, and ends. */
#ifndef ZAP_SPARK_H
#define ZAP_SPARK_H

#include "sdk.h"
#include "zap.h"
#include "collide.h"

typedef struct ZapSpark {
    Zap *zap;                       /* +0x00: the zap it came from (its work) */
    Uint8 culled;                   /* +0x04: the draw's answer (model_draw_motion): 1 at creation and while not drawn; 0 lets it add its area */
    Uint8 unk_05[3];
    Float off;                      /* +0x08: its offset across from the zap's x (made with it) */
    NJS_POINT3 pos;                 /* +0x0C: its place: the zap's x + off, the zap's y and z */
    HitBox box;                     /* +0x18: its area (box_init, four points) */
} ZapSpark;

void zap_spark_draw(void *work);                /* 8C0B07F8 */
void zap_spark_update(void *work);              /* 8C0B0878 */
void zap_spark_make(Zap *z, Float off);         /* 8C0B09AC */

#endif
