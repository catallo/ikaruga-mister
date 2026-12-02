/* nj_palette.c: Ninja's palette loader: njLoadPaletteData reads a palette file's PVPL chunk into the palette (the
   colours) and the NJS_TEXPALETTE fields; njSetPaletteBank sets the palette bank in the current texture word. */
#include "nj_palette.h"

/* 8C05A05C: the palette bank (six bits) at bits 21 to 26 of the current texture word (nj_tex_state's +0xC) */
void njSetPaletteBank(Uint32 bank)
{
    nj_tex_state->tcw = (nj_tex_state->tcw & 0xF81FFFFF) | ((bank & 0x3F) << 21);
}

/* 8C05A25E: a palette file's chunk data, read into pl: the texture state's palette bank set from the chunk's bank, the
   colours (size - 8 bytes after the header) copied to pl->palette, and the bank, offset, count and mode into pl;
   1. -1, and nothing else, when the chunk is not 'PVPL' */
Sint32 njLoadPaletteData(void *data, NJS_TEXPALETTE *pl)
{
    NJS_PVPL_HEAD *h = (NJS_PVPL_HEAD *)data;

    njInitTextureErrStat();
    if (h->chunk != 0x4C505650) return -1;
    njSetPaletteBank(h->bank);
    syMemCopy(pl->palette, h + 1, h->size - 8);
    pl->bank = h->bank;
    pl->offset = h->offset;
    pl->count = h->count;
    pl->mode = h->mode;
    return 1;
}
