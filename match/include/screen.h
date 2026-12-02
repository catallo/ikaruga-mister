/* screen.h: the screen's set-up and the fade (match/src/screen.c) */
#ifndef SCREEN_H
#define SCREEN_H

#include "sdk.h"

typedef struct Fade {               /* the fade task's work, 0x8C bytes */
    Uint8 state;
    Uint32 from[4][4];              /* the four corners' a, r, g, b */
    Uint32 to[4][4];
    Float t;                        /* 0 to 1 */
    Float step;
} Fade;

typedef struct TexReload {
    Uint32 index;
    Sint8 *texture;
    Uint32 lod;
} TexReload;

extern NJS_POLYGON_VTX fade_quad[4];    /* the whole screen, drawn over everything in the fade's colour */
extern Uint8 fade_lock;                 /* not 0: no new fade */
extern Uint8 fade_busy;                 /* a fade is running */
extern TexReload tex_reload[16];
extern Uint8 tex_reload_count;

void screen_init(void);
void view_reset(void);
void fade_set(Uint8 a, Uint8 r, Uint8 g, Uint8 b);
void fade_draw(void);
void color_split(Uint32 c0, Uint32 c1, Uint32 c2, Uint32 c3, Uint32 (*out)[4]);
void color_lerp(Float t, Uint32 *from, Uint32 *to, Uint32 *out);
void fade_update(Fade *f);
Fade *fade_start(Uint32 c0, Uint32 c1, Uint32 c2, Uint32 c3, Uint32 frames);
void fade_stop(void);
void fade_reset(void);
void tex_reload_flush(void);

#endif
