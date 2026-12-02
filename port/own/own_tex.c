/* own_tex.c: the port's own textures and palettes (OWNLIB_PLAN.md), in place of nj_texman.c, nj_tex2.c, nj_texfmt.c,
   nj_texsize.c, nj_texload.c and nj_palette.c.

   The game gives two tables (njInitTextureEx): the images (NJS_TEXSYSTEM: a texture in texture memory, known by its
   global index and counted by its users) and the names (NJS_TEXMANAGE: what a texture list's entry points at once it
   is loaded: an image, a palette bank, and the two PowerVR words that draw it). A texture loaded twice is one image;
   a palettised one loaded with several banks is one image under several names. own_texload.c reads the files into
   them through own_tex_enter and own_tex_fill.

   Texture memory is the port's (host/kamui.c gives the room, host/ta.c holds the bytes and decodes them when a strip
   is drawn with the words). An image takes the room the arcade's library took for it, a few unused bytes with some
   kinds included, so that the words are the same in both builds and the two can be compared.

   Not written, because the game has none: the list entries that continue the one before them, the load again at
   another level of detail (njReLoadTextureLodNumG: the game's queue for it is never filled), the kinds with a codebook
   and a palette both. They are counted in own_tex_undone. */
#include "sdk.h"
#include "nj_draw2d.h"
#include "own_tex.h"
#include "own_out.h"

#define NONE 0xFFFFFFFFu            /* no global index (a free image has it), no bank */
#define PALETTE_RAM ((volatile Uint32 *)0xA05F9000)     /* the PowerVR's 1,024 palette entries */

static NJS_TEXMANAGE *names;
static NJS_TEXSYSTEM *images;
static Int names_most, images_most;
static Uint32 own_index = NJD_START_GLOBALINEX;     /* for a texture that brings no global index: counted down */
static Sint32 palette_wide;                         /* the palette's entries are 32 bits (mode 6), not 16 */
unsigned own_tex_undone;

/* ---- the kinds of texture (the second byte of a PVR header's type word) ---- */
enum { MIP = 1, VQ = 2, PAL4 = 4, PAL8 = 8, OBLONG = 16, PLAIN = 32, STRIDE = 64, SMALL = 128, LATE = 256, KNOWN = 512 };
static const Uint16 kinds[] = {
    0,
    KNOWN,                          /* 1: 16 bits a texel, twiddled */
    KNOWN | MIP | LATE,             /* 2: with the smaller levels; the file leaves out its first four bytes */
    KNOWN | VQ,                     /* 3: a codebook of 256 blocks of 2 x 2 texels, a byte a block */
    KNOWN | VQ | MIP,               /* 4 */
    KNOWN | PAL4 | OBLONG,          /* 5: four bits a texel into a palette of 16 */
    KNOWN | PAL4 | MIP,             /* 6 */
    KNOWN | PAL8 | OBLONG,          /* 7: a byte a texel into a palette of 256 */
    KNOWN | PAL8 | MIP,             /* 8 */
    KNOWN | OBLONG | PLAIN,         /* 9: a rectangle, row by row */
    0,
    KNOWN | OBLONG | PLAIN | STRIDE,    /* 0xB: row by row, the rows as long as the stride register says */
    0,
    KNOWN | OBLONG,                 /* 0xD: a twiddled rectangle */
    0, 0,
    KNOWN | VQ | SMALL,             /* 0x10: a codebook of fewer blocks: the file has only those */
    KNOWN | VQ | SMALL | MIP,       /* 0x11 */
    KNOWN | MIP                     /* 0x12: as 2, the file whole */
};

static Uint32 kind_of(const NJS_TEXSURFACE *s)
{
    return kinds[s->Type >> 24];
}

/* the bytes of a small codebook in its file: 16 blocks for the textures to 16 x 16, 32 for 32 x 32 and 128 for 64 x 64;
   with the smaller levels 16, 64 and 256 */
static Uint32 book_bytes(const NJS_TEXSURFACE *s)
{
    Uint32 side = s->nWidth, mip = kind_of(s) & MIP;

    return side <= 16 ? 128 : side == 32 ? (mip ? 512 : 256) : (mip ? 2048 : 1024);
}

/* the surface of a texture of this type word and size: its PowerVR bits and the bytes it takes. 0 when it is no
   texture this library keeps */
static int shape(NJS_TEXSURFACE *s, Uint32 type, Uint32 w, Uint32 h)
{
    Uint32 kind = type >> 8 & 0xFF, colour = type & 0xFF, k, cw, ch, texels = w * h, levels, bytes;

    k = kind < sizeof kinds / sizeof kinds[0] ? kinds[kind] : 0;
    for (cw = 0; cw < 8 && w != 8u << cw; cw++) ;
    for (ch = 0; ch < 8 && h != 8u << ch; ch++) ;
    if (k == 0 || cw == 8 || ch == 8 || (w != h && !(k & OBLONG))) return 0;
    if (!(k & (PAL4 | PAL8)) && colour > NJD_TEXFMT_BUMP) return 0;
    if ((k & SMALL) && w > 64) return 0;

    /* a mip-mapped texture's levels, from 1 x 1 to its own, are a third more than its own: (4 texels - 1) / 3; with
       the three unused texels the PowerVR has before them, 4 x levels */
    levels = (texels + 2) / 3;
    if (k & VQ) {
        /* a byte for each block of 2 x 2 texels, after the codebook (the arcade's library gave an 8 x 8 texture 16
           bytes more and a mip-mapped one 10) */
        bytes = k & MIP ? levels + 10 : texels / 4 + (!(k & SMALL) && w == 8 ? 16 : 0);
        bytes += 2048;
    } else if (k & PAL4) {
        bytes = k & MIP ? 2 * levels + 20 : texels / 2;        /* (20 and 8 more: the arcade's library again) */
    } else if (k & PAL8) {
        bytes = k & MIP ? 4 * levels + 8 : texels;
    } else {
        bytes = k & MIP ? 8 * levels : 2 * texels;
    }
    s->Type = type << 16 | (k & SMALL ? NJD_SURFACETYPE_SMALLVQ_TEXTURE : NJD_SURFACETYPE_TEXTURE);
    s->BitDepth = NJD_BITDEPTH_16;
    s->PixelFormat = k & PAL4 ? NJD_PIXELFORMAT_PALETTIZED_4BPP : k & PAL8 ? NJD_PIXELFORMAT_PALETTIZED_8BPP : colour << 27;
    s->nWidth = w;
    s->nHeight = h;
    s->fSurfaceFlags = (k & MIP ? NJD_SURFACEFLAGS_MIPMAPED : 0) | (k & VQ ? NJD_SURFACEFLAGS_VQ : 0)
                     | (k & PLAIN ? NJD_SURFACEFLAGS_NOTWIDDLED : 0) | (k & STRIDE ? NJD_SURFACEFLAGS_STRIDE : 0)
                     | (k & (PAL4 | PAL8) ? NJD_SURFACEFLAGS_PALETTIZED : 0) | cw << 3 | ch;
    s->TextureSize = bytes;
    if (k & SMALL)      /* its file's bytes: the small codebook, then the index */
        s->TextureSize = bytes - 2048 + book_bytes(s);
    return 1;
}

/* the room a surface takes in texture memory: its bytes; a small-codebook texture has a whole codebook's room and
   (as the arcade's library asked for it) a third and 16 bytes more for the smaller levels */
static Uint32 room(const NJS_TEXSURFACE *s)
{
    Uint32 k = kind_of(s), index = s->nWidth * s->nHeight / 4;

    if (!(k & SMALL)) return s->TextureSize;
    return 2048 + index + (k & MIP ? index / 3 + 16 : 0);
}

/* a name's two PowerVR words from its image: the size's codes for the TSP word; the format, the flags and the place
   (in 8-byte units) for the texture word, with the palette bank where the palettised formats have it (an 8-bit palette
   has only the bank's top two bits) */
static void words(NJS_TEXMANAGE *m)
{
    const NJS_TEXSURFACE *s = &m->texsys->texsurface;
    Uint32 k = kind_of(s);

    m->tspparam = s->fSurfaceFlags & 0x3F;
    m->texparam = ((s->fSurfaceFlags | s->PixelFormat) & 0xFF800000) | (Uint32)s->pSurface >> 3;
    if (k & PAL4) m->texparam = (m->texparam & 0xF81FFFFF) | (m->bank & 0x3F) << 21;
    if (k & PAL8) m->texparam = (m->texparam & 0xF81FFFFF) | (m->bank & 0x30) << 21;
}

/* ---- the two tables ---- */

/* the first name whose image has this global index (and, unless any will do, this bank) */
static NJS_TEXMANAGE *name_of(Uint32 index, Uint32 bank, int any)
{
    Int i;

    for (i = 0; i < names_most; i++) {
        NJS_TEXMANAGE *m = &names[i];

        if (m->texsys != 0 && m->texsys->globalIndex == index && (any || m->bank == bank)) return m;
    }
    return 0;
}

static NJS_TEXMANAGE *free_name(void)
{
    Int i;

    for (i = 0; i < names_most; i++)
        if (names[i].texsys == 0) return &names[i];
    return 0;
}

static NJS_TEXSYSTEM *free_image(void)
{
    Int i;

    for (i = 0; i < images_most; i++)
        if (images[i].globalIndex == NONE) return &images[i];
    return 0;
}

static void clear_name(NJS_TEXMANAGE *m)
{
    m->tspparam = 0, m->texparam = 0, m->bank = NONE, m->texsys = 0, m->count = 0, m->texflag = 0;
}

static void clear_image(NJS_TEXSYSTEM *im)
{
    static const NJS_TEXSURFACE none;

    im->globalIndex = NONE, im->texsurface = none, im->count = 0;
}

/* texture n of the list is entered under a global index (NONE: one of the library's own) and a bank, its kind and
   size from its header: OWN_TEX_SHARED when the tables had its image (the list's entry points at a name of it),
   OWN_TEX_FRESH when it is new, with room in texture memory for own_tex_fill to fill; OWN_TEX_FAILED without room in
   the tables or in texture memory, or for a kind this library does not keep */
Sint32 own_tex_enter(NJS_TEXLIST *list, Sint32 n, Uint32 index, Uint32 bank, const NJS_PVRHEADERDATA *head,
                     NJS_TEXMANAGE **name)
{
    Uint32 kind = head->nTextureType >> 8 & 0xFF;
    Uint32 k = kind < sizeof kinds / sizeof kinds[0] ? kinds[kind] : 0;
    NJS_TEXMANAGE *m, *has;
    NJS_TEXSYSTEM *im;
    Sint32 how = OWN_TEX_SHARED;

    if (index == NONE) index = own_index--;
    has = name_of(index, 0, 1);
    m = has;
    if (has != 0 && (k & (PAL4 | PAL8))) {
        m = name_of(index, bank, 0);
        if (m == 0) {                           /* its image under another bank: another name */
            m = free_name();
            if (m == 0) return OWN_TEX_FAILED;
            m->bank = bank;
            m->texsys = has->texsys;
            m->texflag = has->texflag;
            words(m);
        }
    }
    if (has == 0) {
        Uint32 at;

        m = free_name();
        im = free_image();
        if (m == 0 || im == 0) return OWN_TEX_FAILED;
        if (!shape(&im->texsurface, head->nTextureType, head->nWidth, head->nHeight)) {
            if (kind >= 0x13 && kind <= 0x16) own_tex_undone++;
            return OWN_TEX_FAILED;
        }
        at = ika_tex_take(room(&im->texsurface));
        if (at == NONE) return OWN_TEX_FAILED;
        im->texsurface.pSurface = (Uint32 *)at;
        im->globalIndex = index;
        m->texsys = im;
        m->bank = k & (PAL4 | PAL8) ? bank : NONE;
        words(m);
        how = OWN_TEX_FRESH;
    }
    m->count++;
    m->texsys->count++;
    list->textures[n].texaddr = (Uint32)m;
    list->textures[n].attr |= NJD_TEXATTR_REGISTRATION;
    *name = m;
    return how;
}

/* n bytes of a texture's file, the ones from `from` on after its header, put where they belong in its room */
void own_tex_fill(const NJS_TEXMANAGE *m, const Sint8 *bytes, Uint32 from, Uint32 n)
{
    const NJS_TEXSURFACE *s = &m->texsys->texsurface;
    Uint32 k = kind_of(s), at = (Uint32)s->pSurface, most = s->TextureSize, c;

    if (k & SMALL) {            /* the codebook's blocks in use, then the index, which is after a whole codebook's room */
        Uint32 book = book_bytes(s);

        if (from < book) {
            c = book - from < n ? book - from : n;
            ika_vram_write(at + from, bytes, c);
            bytes += c, from += c, n -= c;
        }
        at += 2048 - book;
    }
    if (k & LATE) at += 4, most -= 4;
    if (n != 0 && from < most) ika_vram_write(at + from, bytes, n < most - from ? n : most - from);
}

/* a name let go by one user: its image with it, and the image's room when no user is left */
static Sint32 release(NJS_TEXMANAGE *m)
{
    NJS_TEXSYSTEM *im = m->texsys;

    if (im == 0) return -1;
    if (m->count > 0) m->count--;
    if (im->count > 0 && --im->count == 0) ika_tex_give((Uint32)im->texsurface.pSurface);
    if (im->count <= 0) clear_image(im);
    if (m->count <= 0) clear_name(m);
    return 1;
}

/* a load that went wrong after own_tex_enter: the list's entry as it was before it */
void own_tex_leave(NJS_TEXLIST *list, Sint32 n)
{
    NJS_TEXNAME *t = &list->textures[n];

    release((NJS_TEXMANAGE *)t->texaddr);
    t->attr &= ~NJD_TEXATTR_REGISTRATION;
    t->texaddr = 0;
}

/* ---- what the game calls ---- */

void njInitTextureEx(NJS_TEXMANAGE *pmng, Int nmng, NJS_TEXSYSTEM *psys, Int nsys)
{
    Int i;

    names = pmng, names_most = nmng;
    images = psys, images_most = nsys;
    for (i = 0; i < nmng; i++) clear_name(&names[i]);
    for (i = 0; i < nsys; i++) clear_image(&images[i]);
}

/* every image's room given back, the tables empty */
void njExitTexture(void)
{
    Int i;

    for (i = 0; i < images_most; i++)
        if (images[i].globalIndex != NONE) ika_tex_give((Uint32)images[i].texsurface.pSurface);
    njInitTextureEx(names, names_most, images, images_most);
}

/* a list's entry before it is loaded: the file's name, and with the attribute NJD_TEXATTR_GLOBALINDEX the global index
   to load it under (NJD_TEXATTR_PALGLOBALINDEX: a bank in the top six bits too) */
void njSetTextureName(NJS_TEXNAME *texname, void *addr, Uint32 globalIndex, Uint32 attr)
{
    texname->filename = addr;
    texname->attr = attr;
    texname->texaddr = globalIndex;
}

/* the list's loaded textures let go; -1 when one of them had no image */
Sint32 njReleaseTexture(NJS_TEXLIST *texlist)
{
    Uint32 i;
    Sint32 all = 1;

    for (i = 0; i < texlist->nbTexture; i++) {
        NJS_TEXNAME *t = &texlist->textures[i];

        if (!(t->attr & NJD_TEXATTR_REGISTRATION)) continue;
        if (release((NJS_TEXMANAGE *)t->texaddr) < 0) all = -1;
        t->attr &= ~NJD_TEXATTR_REGISTRATION;
        t->texaddr = 0;
    }
    return all;
}

/* the list the texture numbers are of: the draw state's word 10 */
Sint32 njSetTexture(NJS_TEXLIST *texlist)
{
    nj_param[10] = (Uint32)texlist;
    return 1;
}

/* texture n of the list is the one drawn with: its size into the TSP word, its texture word */
Sint32 njSetTextureNum(Uint32 n)
{
    const NJS_TEXMANAGE *m = (const NJS_TEXMANAGE *)((NJS_TEXLIST *)nj_param[10])->textures[n].texaddr;

    nj_param[2] = (nj_param[2] & 0xFFFFFFC0) | (m->tspparam & 0x3F);
    nj_param[3] = m->texparam;
    return 1;
}

/* the texture of that global number is the one drawn with, whichever list it is of (the test program's text: its font
   is number 0); -1 when none is loaded by that number */
Sint32 njSetTextureNumG(Uint32 globalIndex)
{
    const NJS_TEXMANAGE *m = name_of(globalIndex, 0, 1);

    if (m == 0) return -1;
    nj_param[2] = (nj_param[2] & 0xFFFFFFC0) | (m->tspparam & 0x3F);
    nj_param[3] = m->texparam;
    return 1;
}

/* the TSP word's two clamp bits */
void njTextureClampMode(Int mode)
{
    nj_param[2] = (nj_param[2] & 0xFFFE7FFF) | mode;
}

Sint32 njReLoadTextureLodNumG(Uint32 globalIndex, Sint8 *pTexture, Uint32 lod)
{
    own_tex_undone++;
    return -1;
}

/* ---- the palettes ---- */

/* the form of the palette's entries: 0 ARGB1555, 1 RGB565, 2 ARGB4444 (16 bits each), 6 ARGB8888 */
void njSetPaletteMode(Uint32 mode)
{
    palette_wide = mode == 6;
    kmySetPaletteMode(palette_wide ? 3 : mode <= 2 ? mode : 0);
}

/* count entries from the one at offset */
void njSetPaletteData(Sint32 offset, Sint32 count, void *data)
{
    Sint32 i;

    for (i = 0; i < count; i++)
        PALETTE_RAM[offset + i] = palette_wide ? ((const Uint32 *)data)[i] : ((const Uint16 *)data)[i];
}

/* a palette file's bytes (a PVPL chunk: the tag, its size, then the form, the bank, the first entry and the count,
   16 bits each, and the entries) into pl, the entries copied to pl->palette; -1 when it is no palette */
Sint32 njLoadPaletteData(void *data, NJS_TEXPALETTE *pl)
{
    const Uint32 *head = (const Uint32 *)data;
    const Sint16 *field = (const Sint16 *)(head + 2);
    const Uint8 *from = (const Uint8 *)(head + 4);
    Uint8 *to = (Uint8 *)pl->palette;
    Uint32 i;

    if (head[0] != 0x4C505650) return -1;       /* 'PVPL' */
    for (i = 0; i + 8 < head[1]; i++) to[i] = from[i];
    pl->mode = (Uint8)field[0];
    pl->bank = field[1];
    pl->offset = field[2];
    pl->count = field[3];
    return 1;
}
