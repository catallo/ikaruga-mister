/* hold_strip.c: the strip a side of the holding task makes (hold_strip.h): its task, and its first quad. */
#include "sdk.h"
#include "task.h"
#include "camera.h"
#include "strip_3d.h"
#include "hold_strip.h"

extern void hold_strip_update(void *work);                   /* 8C0CE8F0: the strip's update (hold_strip_update.c) */

/* 8C0CEF98: makes a strip (task hold_strip_update and strip_3d_draw, work 0x3C4, list 2) when there is room: its colour
   (byte 0), its flags (byte 7, with 8 added when the colour is not 0), its place (+0x18), its float a (+0x14) and
   its angle (+0xC; +0x10 is the angle turned by a half turn, toward 0); its quads (16 pairs of vertices at +0xB8, 0x30
   apart) are set to the camera's distance (negated); its first quad's place is its place; its count (+3) is 1 after */
void hold_strip_make(Float a, Uint32 colour, Uint32 flags, Float *pos, Sint32 angle)
{
    Uint8 *t;
    Uint32 i;
    Uint32 off;
    Float d;

    t = task_create(hold_strip_update, strip_3d_draw, 0x3C4, 2);
    if (t != 0) {
        if (colour != 0) {
            flags |= 8;
        }
        t[0] = (Uint8)colour;
        *(Float *)(t + 0x18) = pos[0];
        *(Float *)(t + 0x1C) = pos[1];
        *(Float *)(t + 0x20) = pos[2];
        *(Float *)(t + 0x14) = a;
        *(Sint32 *)(t + 0xC) = angle;
        t[1] = 0;
        t[2] = 0;
        t[7] = (Uint8)flags;
        t[6] = 0x10;
        if (angle > 0) {
            *(Sint32 *)(t + 0x10) = -((angle - 0x8000) >> 1);
        } else {
            *(Sint32 *)(t + 0x10) = -((angle + 0x8000) >> 1);
        }
        *(Sint32 *)(t + 8) = 0x100;
        t[3] = 0;
        t[4] = 0;
        d = (Float)(-DAT_8c1e7e90->dist);
        off = 0;
        for (i = 0; i < 0x20; i += 2) {
            *(Float *)(t + 0xB8 + off) = d;
            *(Float *)(t + 0xB8 + off + 0x18) = d;
            off += 0x30;
        }
        *(Float *)(t + 0x30 + t[3] * 8) = *(Float *)(t + 0x18);
        *(Float *)(t + 0x34 + t[3] * 8) = *(Float *)(t + 0x1C);
        *(Float *)(t + 0x2C) = 0.0f;
        *(Float *)(t + 0x28) = 0.0f;
        *(Float *)(t + 0x24) = 0.0f;
        t[5] = 0xFF;
        t[3] = t[3] + 1;
    }
}
