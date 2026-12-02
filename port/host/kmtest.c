/* kmtest.c: IKA_KMTEST=1 runs this in place of the game: Ninja's own set-up, frame and 2D draw routines (match/src)
   over host/kamui.c, with a coloured polygon, a twiddled RGB565 texture and a palettised one (palette RAM written
   by njSetPaletteData), a background plane and the frame's passes. A check of the Kamui layer without the game's
   own code (and its texture loads, which are other routines still). */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ta.h"

typedef uint32_t u32;
extern int njInitSystem(int mode, int frame, int count);
extern void njInitDevice(void);
extern void njInitVertexBufferEx(void *info);
extern void njStartDraw(void);
extern int njRender(void);
extern void njWaitVBlank(void);
extern void njSetBackColor(u32 a, u32 b, u32 c);
extern void njDrawPolygon2DExStart(int trans);
extern void njDrawPolygon2DExSetData(void *p, int n);
extern void njDrawPolygon2DExEnd(void);
extern void njDrawTexture2DExStart(int trans);
extern void njDrawTexture2DExSetData(void *p, int n);
extern void njDrawTexture2DExEnd(void);
extern void njSetPaletteMode(u32 mode);
extern void njSetPaletteData(int offset, int count, void *data);
extern u32 *nj_param;
extern float nj_back_w, nj_back_h;
extern int kmyAllocateArea(u32 flag, u32 size, u32 **pp);
extern void kmyCopyToTexture(char *dst, const char *src, u32 count, u32 flag);

static u32 spread(u32 v) { u32 i = 0, k; for (k = 0; v >> k; k++) i |= (v >> k & 1) << (2 * k); return i; }
static u32 F(float x) { u32 u; memcpy(&u, &x, 4); return u; }

void ika_kamui_test(void)
{
    struct { void *vb; u32 size, texmem; int nowait, npass, ntex, nsvq; struct { int presort; int size[5]; } pass[8]; } info;
    static uint16_t tex[64 * 64], pal16[256];
    static uint8_t pix[64 * 64];
    u32 *t1 = 0, *t2 = 0;
    int x, y, f;

    njInitDevice();
    njInitSystem(0x38, 0, 1);
    memset(&info, 0, sizeof info);
    info.vb = malloc(0x500000);
    info.size = 0x500000;
    info.texmem = 0x200000;
    info.npass = 1;
    info.ntex = 1024;
    info.nsvq = 128;
    info.pass[0].size[0] = 0x8000; info.pass[0].size[2] = 0x8000; info.pass[0].size[4] = 0x2000;
    njInitVertexBufferEx(&info);
    nj_back_w = 640; nj_back_h = 480;

    for (y = 0; y < 64; y++)
        for (x = 0; x < 64; x++) {
            int chk = (x >> 3 ^ y >> 3) & 1;
            tex[spread((u32)y) | spread((u32)x) << 1] = chk ? 0xFFFF : (uint16_t)((x >> 1) << 11 | y << 5 | 31);
            pix[spread((u32)y) | spread((u32)x) << 1] = (uint8_t)((x / 8 + y / 8 * 8) & 255);
        }
    for (x = 0; x < 256; x++) pal16[x] = (uint16_t)(0x8000 | (x & 31) << 10 | ((x * 7) & 31) << 5 | (255 - x) >> 3);
    kmyAllocateArea(0, sizeof tex, &t1);
    kmyCopyToTexture((char *)t1, (const char *)tex, sizeof tex, 0);
    kmyAllocateArea(0, sizeof pix, &t2);
    kmyCopyToTexture((char *)t2, (const char *)pix, sizeof pix, 0);
    njSetPaletteMode(0);
    njSetPaletteData(0, 256, pal16);
    fprintf(stderr, "kmtest: textures at %p and %p\n", (void *)t1, (void *)t2);

    for (f = 0; f < 3; f++) {
        u32 pv[4][4] = { { F(20), F(20), F(1), 0xFFFF0000 }, { F(220), F(20), F(1), 0xFF00FF00 },
                         { F(20), F(180), F(1), 0xFF0000FF }, { F(220), F(180), F(1), 0xFFFFFF00 } };
        u32 tv[4][6] = { { F(260), F(20), F(1), F(0), F(0), 0xFFFFFFFF }, { F(460), F(20), F(1), F(1), F(0), 0xFFFFFFFF },
                         { F(260), F(180), F(1), F(0), F(1), 0xFFFFFFFF }, { F(460), F(180), F(1), F(1), F(1), 0xFFFFFFFF } };
        u32 uv[4][6];
        u32 sv[4][4] = { { F(100), F(100), F(2), 0x80FFFFFF }, { F(400), F(100), F(2), 0x80FFFFFF },
                         { F(100), F(300), F(2), 0x80FFFFFF }, { F(400), F(300), F(2), 0x80FFFFFF } };
        njStartDraw();
        njSetBackColor(0xFF203060, 0xFF203060, 0xFF402060);
        njDrawPolygon2DExStart(0);
        njDrawPolygon2DExSetData(pv, 4);
        njDrawPolygon2DExEnd();
        nj_param[2] = (nj_param[2] & ~0x3Fu) | 0x1B;                       /* 64 x 64 */
        nj_param[3] = 1u << 27 | (u32)(uintptr_t)t1 >> 3;                  /* RGB565, twiddled */
        njDrawTexture2DExStart(0);
        njDrawTexture2DExSetData(tv, 4);
        njDrawTexture2DExEnd();
        memcpy(uv, tv, sizeof uv);
        for (y = 0; y < 4; y++) uv[y][0] = F(*(float *)&tv[y][0] - 240 + 20 + 0), uv[y][1] = F(*(float *)&tv[y][1] + 190);
        nj_param[3] = 6u << 27 | (u32)(uintptr_t)t2 >> 3;                  /* 8-bit palette, bank 0 */
        njDrawTexture2DExStart(0);
        njDrawTexture2DExSetData(uv, 4);
        njDrawTexture2DExEnd();
        njDrawPolygon2DExStart(1);
        njDrawPolygon2DExSetData(sv, 4);
        njDrawPolygon2DExEnd();
        njRender();
        njWaitVBlank();
    }
}
