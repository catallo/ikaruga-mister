/* own_tex.h: the port's own textures (own_tex.c), for the files that load them (own_texload.c) and draw with them: a
   loaded entry of a texture list points (texaddr) at an NJS_TEXMANAGE, whose tspparam has the size's bits of the TSP
   word and texparam the texture word, and whose image's texsurface.Type has the PVR header's type word in its top
   half. */
#ifndef OWN_TEX_H
#define OWN_TEX_H
#include "sdk.h"

enum { OWN_TEX_FAILED = -1, OWN_TEX_FRESH = 0, OWN_TEX_SHARED = 1 };

Sint32 own_tex_enter(NJS_TEXLIST *list, Sint32 n, Uint32 index, Uint32 bank, const NJS_PVRHEADERDATA *head,
                     NJS_TEXMANAGE **name);
void own_tex_fill(const NJS_TEXMANAGE *m, const Sint8 *bytes, Uint32 from, Uint32 n);
void own_tex_leave(NJS_TEXLIST *list, Sint32 n);
Sint32 njLoadPaletteData(void *data, NJS_TEXPALETTE *pl);

extern unsigned own_tex_undone;     /* what the game asked of the textures that is not written */

#endif
