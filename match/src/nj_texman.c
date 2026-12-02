/* nj_texman.c: Ninja's texture manager: the texture systems (NJS_TEXSYSTEM) and the manage entries
   (NJS_TEXMANAGE) that texture lists point at, the PVR words of the current texture, the texture loads into
   texture memory, and the palettes. Kamui's routines (km*, kmy*) are called, not decompiled. */
#include "nj_texman.h"

/* Kamui and the libraries, as they are called here (the port replaces Kamui) */
Sint32 kmFreeTexture(NJS_TEXSURFACE *s);
void kmySetPaletteMode(Uint32 mode);
void kmyCopyToTexture(Sint8 *dst, Sint8 *src, Uint32 count, Uint32 flag);
Sint32 kmtex_ConfirmSmallVQ(NJS_TEXSURFACE *s, Uint32 a, Uint32 **pp, Uint32 b, Uint32 **q);
Sint32 kmyAllocateSmallVQArea(Uint32 flag, Sint32 r, Uint32 **pp);
Sint32 kmyAllocateArea(Uint32 flag, Uint32 size, Uint32 **pp);
void kmyRequestCallback(Sint32 n);
Sint32 njCheckTextureFormatLow(NJS_TEXSURFACE *s, Uint32 width, Uint32 height, Uint32 type);
Sint32 strlen(const char *s);
extern Uint8 _ctype[];
extern Sint32 _nj_SVQCodeBookSize[];
extern Sint32 _nj_SVQIndexSize[];
extern Sint32 _nj_SVQCodeBookSizeMM[];
extern Sint32 _nj_SVQIndexSizeMM[];

/* the data the texture manager owns (8C11EF48 to 8C11EF54, 8C11EF84, 8C11EF88; 8C11ECC8 is nj_tex_state) */
NJS_TEXMANAGE *_nj_texmanage;       /* 8C11EF48: the manage entries (0x18 bytes each) */
Int _nj_texmanagesize;              /* 8C11EF4C */
NJS_TEXSYSTEM *_nj_texsys;          /* 8C11EF50: the texture systems (0x28 bytes each) */
Int _nj_texsyssize;                 /* 8C11EF54 */
Uint32 _nj_palette_mode_;           /* 8C11EF84 */
Sint32 _nj_palette_bpp_;            /* 8C11EF88: 16 or 32 */
NJ_TEXSTATE *nj_tex_state;          /* 8C11ECC8 */
Uint32 nj_tex_flags;                /* 8C11ECF0: bit 0x100 chooses the small VQ area's kind */

/* 8C03CD00: the global index and bank of texlist's texture n, from its manage entry (or its own address and
   palette index); 1 when it is now entered in the texture manager, 0 when it is a plain index, -1 without memory */
Sint32 njCheckAttrGlobalIndex(NJS_TEXLIST *texlist, Uint32 n, Uint32 *globalIndex, Uint32 *bank)
{
    NJS_TEXNAME *tn = &texlist->textures[n];
    NJS_TEXMANAGE *m;
    NJS_TEXMANAGE *pm;
    Sint32 idx;

    if ((tn->attr & NJD_TEXATTR_TEXCONTINUE) && n > 0) {
        /* a texture that continues the one before it: the same texture system, if the manager has it */
        pm = (NJS_TEXMANAGE *)texlist->textures[n - 1].texaddr;
        *bank = (tn->texaddr & NJD_TEXBANK_MASK) >> NJD_TEXBANK_SHIFT;
        *globalIndex = pm->texsys->globalIndex;
        idx = njSearchTexManageBank(*globalIndex, *bank);
        if (idx >= 0) {
            m = &_nj_texmanage[idx];
            tn->texaddr = (Uint32)m;
            m->texsys->count++;
            m->count++;
            return 1;
        }
        if (njGetTexManageNum(&m, 0) < 0) return -1;
        tn->texaddr = (Uint32)m;
        m->bank = *bank;
        m->texsys = pm->texsys;
        m->count = 1;
        m->texsys->count++;
        m->texflag = pm->texflag;
        njSetTextureParamEx(m);
        return 1;
    }
    if (tn->attr & NJD_TEXATTR_GLOBALINDEX) {
        *globalIndex = tn->texaddr;
        *bank = -1;
        return 0;
    }
    *globalIndex = (tn->attr & NJD_TEXATTR_PALGLOBALINDEX) ? (tn->texaddr & NJD_TEXPALGLOBAL_MASK) : -1;
    *bank = (tn->texaddr & NJD_TEXBANK_MASK) >> NJD_TEXBANK_SHIFT;
    return 0;
}

/* 8C03D0FE: the level (log2) of the smaller of a texture's width and height: 0 for 1 to 10 for 1024, -1 otherwise */
Sint32 njGetTextureLevel(Uint32 w, Uint32 h)
{
    Uint32 m = (w >= h) ? h : w;

    switch (m) {
    case 1: return 0;
    case 2: return 1;
    case 4: return 2;
    case 8: return 3;
    case 16: return 4;
    case 32: return 5;
    case 64: return 6;
    case 128: return 7;
    case 256: return 8;
    case 512: return 9;
    case 1024: return 10;
    }
    return -1;
}

/* 8C05A12C: the palette mode: the PVR's (0, 1, 2 or 3 for mode 6, which is 32 bits); the palette is 16 bits otherwise */
void njSetPaletteMode(Uint32 mode)
{
    _nj_palette_mode_ = mode;
    if (mode == 6) {
        _nj_palette_bpp_ = 32;
        kmySetPaletteMode(3);
        return;
    }
    kmySetPaletteMode(mode <= 2 ? mode : 0);
    _nj_palette_bpp_ = 16;
}

/* 8C05A19E: palette entries offset.. offset+count-1 from data: 16-bit colours stored as 32-bit words in the PVR's
   palette RAM (0xA05F9000), or copied as they are when the palette is 32 bits */
void njSetPaletteData(Sint32 offset, Sint32 count, void *data)
{
    Uint16 *p = (Uint16 *)data;
    Sint32 i;

    if (_nj_palette_bpp_ != 16) {
        syMemCopy4((void *)(0xA0000000 | (0x5F9000 + 4 * offset)), data, count);
        return;
    }
    for (i = offset; i < offset + count; i++)
        *(Uint32 *)(0xA0000000 | (0x5F9000 + 4 * i)) = *p++;
}

/* 8C05A5DC: the texture list's textures that are registered (BIT_21) are released from the texture manager;
   1, or -1 with the index of the first that fails in _nj_texerr_.n */
Sint32 njReleaseTexture(NJS_TEXLIST *texlist)
{
    Uint32 i;
    Sint32 rc = 1;
    Sint32 r;
    NJS_TEXNAME *tn;

    for (i = 0; i < texlist->nbTexture; i++) {
        tn = &texlist->textures[i];
        if (tn->attr & NJD_TEXATTR_REGISTRATION) {
            r = njReleaseTextureLN((NJS_TEXMANAGE *)tn->texaddr);
            if (r < 0 && rc != -1) {
                rc = -1;
                _nj_texerr_.n = i;
            }
            tn->attr &= ~NJD_TEXATTR_REGISTRATION;
            tn->texaddr = 0;
        }
    }
    return rc;
}

/* 8C05A704: one manage entry released: its count falls, and when its texture system has none left, the texture
   memory of the system goes (kmFreeTexture); the entry itself is freed (njFreeTexManage) */
Sint32 njReleaseTextureLN(NJS_TEXMANAGE *m)
{
    if (m->texsys == 0) return -1;
    if (m->count > 0) m->count--;
    if (m->texsys->count > 0) {
        m->texsys->count--;
        if (m->texsys->count == 0) {
            kmFreeTexture(&m->texsys->texsurface);
            nj_tex_state->unk_1c = -1;
        }
    }
    njFreeTexManage(m);
    return 1;
}

/* 8C05AD30: a texture name: its file or memory address, the global index and the attribute */
void njSetTextureName(NJS_TEXNAME *texname, void *addr, Uint32 globalIndex, Uint32 attr)
{
    texname->filename = addr;
    texname->attr = attr;
    texname->texaddr = globalIndex;
}

/* 8C05AD38: a texture size (8 to 1024) as the TSP word's code (0 to 7); other values are given back as they are */
Uint32 ConvertUVnum(Uint32 n)
{
    switch (n) {
    case 8: return 0;
    case 16: return 1;
    case 32: return 2;
    case 64: return 3;
    case 0x80: return 4;
    case 0x100: return 5;
    case 0x200: return 6;
    case 0x400: return 7;
    }
    return n;
}

/* 8C05AD8E: the manage entry's TSP word (its size codes) and texture word (the surface's address, format, flags and
   the palette bank for the palettised formats) from its texture system's surface */
void njSetTextureParamEx(NJS_TEXMANAGE *m)
{
    NJS_TEXSURFACE *s = &m->texsys->texsurface;
    Uint32 p, type;

    m->tspparam = (ConvertUVnum(s->nWidth) << 3 & 0xFFFFFFF8) | ConvertUVnum(s->nHeight);
    type = (s->Type >> 16) & 0xFF00;
    p = ((s->fSurfaceFlags | s->PixelFormat) & 0xFF800000) | ((Uint32)s->pSurface >> 3);
    switch (type) {
    case 0x500: case 0x600: case 0x1300: case 0x1400:
        p = (p & 0xF81FFFFF) | ((m->bank & 63) << 21);
        break;
    case 0x700: case 0x800: case 0x1500: case 0x1600:
        p = (p & 0xF81FFFFF) | ((m->bank & 48) << 21);
        break;
    }
    m->texparam = p;
}

/* 8C05C1B8: a string made upper case in place (the letters a to z); the end of the string is given back */
Sint8 *nj_upper_str(Sint8 *p)
{
    Uint8 c;

    while (*p) {
        c = *(Uint8 *)p;
        if (_ctype[c] & 2) c -= 32;
        *p = c;
        p++;
    }
    return p;
}

/* 8C05C1E0: the file name namesrc, with addext (".PVR" and the like) added unless it ends with that already
   (compared upper case); into namedst */
void njCheckFileName(char *namedst, const char *namesrc, const char *addext)
{
    char tail[8];                                      /* the name's last four characters, with the end */
    Sint32 len, i;
    char *d;
    const char *s;
    Sint32 same;

    len = strlen(namesrc);
    for (i = 0; i < 5; i++) {
        tail[i] = namesrc[len - 4 + i];
        if (tail[i] == 0) break;
    }
    for (i = 0; tail[i] != 0; i++)                     /* upper case (nj_upper_str, inline) */
        if (_ctype[(Uint8)tail[i]] & 2) tail[i] -= 32;
    for (d = namedst, s = namesrc; (*d = *s) != 0; d++, s++) ;   /* the name copied */
    same = 0;
    if (tail[0] == '.') {
        for (i = 0; tail[i] == addext[i] && tail[i] != 0; i++) ;
        same = (tail[i] == addext[i]);
    }
    if (!same) {
        for (s = addext; (*d = *s) != 0; d++, s++) ;   /* the extension added */
    }
}

/* 8C05C246: 1 for a palettised texture format (0x500 to 0x800, 0x1300 to 0x1600), 0 otherwise */
Sint32 njCheckPaletteType(Uint32 nTextureType)
{
    switch (nTextureType & 0xFF00) {
    case 0x500: case 0x600: case 0x700: case 0x800:
    case 0x1300: case 0x1400: case 0x1500: case 0x1600:
        return 1;
    }
    return 0;
}

/* 8C05C2B0: the manage entries from m, n of them, all free; -1 */
Sint32 njInitTexManage(NJS_TEXMANAGE *m, Sint32 n)
{
    Sint32 i;

    _nj_texmanage = m;
    _nj_texmanagesize = n;
    for (i = 0; i < n; i++, m++) {
        m->tspparam = 0;
        m->texparam = 0;
        m->bank = -1;
        m->texsys = 0;
        m->count = 0;
        m->texflag = 0;
    }
    return -1;
}

/* 8C05C2DA: the texture systems from s, n of them, all free (globalIndex -1); -1 */
Sint32 njInitTexSystem(NJS_TEXSYSTEM *s, Sint32 n)
{
    Sint32 i;

    _nj_texsys = s;
    _nj_texsyssize = n;
    for (i = 0; i < n; i++, s++) {
        s->globalIndex = -1;
        s->texsurface.Type = 0;
        s->texsurface.BitDepth = 0;
        s->texsurface.PixelFormat = 0;
        s->texsurface.nWidth = 0;
        s->texsurface.nHeight = 0;
        s->texsurface.TextureSize = 0;
        s->texsurface.fSurfaceFlags = 0;
        s->texsurface.pSurface = 0;
        s->count = 0;
    }
    return -1;
}

/* 8C05C30C: the texture system whose global index is globalIndex; its index, or -1 */
Sint32 njSearchTexManage(Uint32 globalIndex)
{
    Sint32 i;

    for (i = 0; i < _nj_texmanagesize; i++) {
        if (_nj_texmanage[i].texsys != 0 && _nj_texmanage[i].texsys->globalIndex == globalIndex)
            return i;
    }
    return -1;
}

/* 8C05C344: a free manage entry, which is given to *pmng (its index is returned); and with psys, a free texture
   system, given to *psys. -1 with texerr 7 when there is none (psys is 0 to pass over the systems) */
Sint32 njGetTexManageNum(NJS_TEXMANAGE **pmng, NJS_TEXSYSTEM **psys)
{
    Sint32 i, j;

    *pmng = 0;
    for (i = 0; i < _nj_texmanagesize; i++) {
        if (_nj_texmanage[i].texsys == 0) {
            *pmng = &_nj_texmanage[i];
            break;
        }
    }
    if (*pmng == 0) {
        _nj_texerr_.texerr = 7;
        return -1;
    }
    if (psys == 0) return i;
    *psys = 0;
    for (j = 0; j < _nj_texsyssize; j++) {
        if (_nj_texsys[j].globalIndex == -1) {
            *psys = &_nj_texsys[j];
            break;
        }
    }
    if (*psys == 0) {
        _nj_texerr_.texerr = 7;
        return -1;
    }
    return i;
}

/* 8C05C3AC: the manage entry for a bank and a texture system's global index: its index, or -1 */
Sint32 njSearchTexManageBank(Uint32 globalIndex, Uint32 bank)
{
    Sint32 i;
    NJS_TEXMANAGE *m;

    for (i = 0; i < _nj_texmanagesize; i++) {
        m = &_nj_texmanage[i];
        if (m->bank == bank && m->texsys != 0 && m->texsys->globalIndex == globalIndex)
            return i;
    }
    return -1;
}

/* 8C05C3DE: a manage entry freed: when its texture system has no entries left, the system is freed too (its
   global index -1, the count of systems down); when the entry has none left, it is cleared */
void njFreeTexManage(NJS_TEXMANAGE *m)
{
    NJS_TEXSYSTEM *s = m->texsys;

    if (s->count <= 0) {
        s->globalIndex = -1;
        s->texsurface.Type = 0;
        s->texsurface.BitDepth = 0;
        s->texsurface.PixelFormat = 0;
        s->texsurface.nWidth = 0;
        s->texsurface.nHeight = 0;
        s->texsurface.TextureSize = 0;
        s->texsurface.fSurfaceFlags = 0;
        s->texsurface.pSurface = 0;
        _nj_tex_count--;
    }
    if (m->count <= 0) {
        m->bank = -1;
        m->tspparam = 0;
        m->texparam = 0;
        m->texsys = 0;
        m->texflag = 0;
    }
}

/* 8C05C46C: a small VQ texture's codebook and index, from the file's bytes offset.. offset+size-1, into the texture's
   memory: the codebook's part, then the index's (their sizes from the level of the texture's size) */
Sint32 njConvertSmallVQToMem(NJS_TEXSURFACE *s, Sint8 *pTexture, Uint32 offset, Uint32 size)
{
    Sint32 level;
    Uint32 cb, ix, n1, n2;

    level = njGetTextureLevel(s->nWidth, s->nHeight);
    if (s->fSurfaceFlags & NJD_SURFACEFLAGS_MIPMAPED) {
        cb = _nj_SVQCodeBookSizeMM[level];
        ix = _nj_SVQIndexSizeMM[level] + 10;
    } else {
        cb = _nj_SVQCodeBookSize[level];
        ix = _nj_SVQIndexSize[level];
    }
    if (cb >= offset) {
        n1 = cb - offset;               /* the codebook's bytes in the window */
        if (size > n1) {
            n2 = size - n1;             /* then the index's */
            if (n2 > ix) n2 = ix;
        } else {
            n1 = size;
            n2 = 0;
        }
    } else {
        n1 = 0;
        n2 = size;
        if (n2 > ix) n2 = ix;
    }
    if (n1 != 0) {
        kmyCopyToTexture((Sint8 *)s->pSurface + offset, pTexture, n1, 0);
        if (n2 != 0)
            kmyCopyToTexture((Sint8 *)s->pSurface + offset + 0x800, pTexture + n1, n2, 0);
    } else if (n2 != 0) {
        kmyCopyToTexture((Sint8 *)s->pSurface + offset - cb + 0x800, pTexture, n2, 0);
    }
    return 0;
}

/* 8C05C5B2: a part of a texture's data (size and offset, to 4 bytes) copied into its surface: 0, 7 past the
   texture's end, or the small VQ conversion for a small VQ texture */
Sint32 njLoadTexturePart(NJS_TEXSURFACE *s, Sint8 *pTexture, Uint32 offset, Uint32 size)
{
    Uint32 sz = size & ~3;
    Uint32 off = offset & ~3;
    Uint32 type, extra, o, cnt;

    if (sz == 0) return 0;
    type = (s->Type >> 16) & 0xFF00;
    if ((s->Type & 0xFFFF) == 3) {
        njConvertSmallVQToMem(s, pTexture, offset, size);
        return 0;
    }
    extra = (type == 0x200) ? 4 : 0;
    o = off + extra;
    if (o >= s->TextureSize) return 7;
    cnt = s->TextureSize - o;
    if (cnt > sz) cnt = sz;
    kmyCopyToTexture((Sint8 *)s->pSurface + o, pTexture, cnt, 0);
    return 0;
}

/* 8C05C724: the texture surface of a manage entry's texture system, from the header pvrh; 1, or -1 with texerr 6 */
Sint32 njGetTexSurfaceEx(NJS_TEXMANAGE *m, NJS_PVRHEADERDATA *pvrh)
{
    if (njCreateTextureSurface(&m->texsys->texsurface, pvrh->nWidth, pvrh->nHeight, pvrh->nTextureType) == 0)
        return 1;
    _nj_texerr_.texerr = 6;
    return -1;
}

/* 8C055BE4: a texture surface's memory: checked, then allocated (small VQ, or the plain area); 0 when it is
   there. The type is the surface's own; a 3 (small VQ) calls the VQ's kind, a 3 back requests the callback */
Sint32 njCreateTextureSurface(NJS_TEXSURFACE *s, Uint32 width, Uint32 height, Uint32 type)
{
    Sint32 rc;

    rc = njCheckTextureFormatLow(s, width, height, type);
    if (rc != 0) return rc;
    if ((s->Type & 0xFFFF) == 3) {
        if (nj_tex_flags & 0x100) {
            rc = kmtex_ConfirmSmallVQ(s, width, &s->pSurface, type, &s->pSurface);
            rc = kmyAllocateSmallVQArea(1, rc, &s->pSurface);
        } else {
            rc = kmtex_ConfirmSmallVQ(s, width, &s->pSurface, type, &s->pSurface);
            rc = kmyAllocateSmallVQArea(0, rc, &s->pSurface);
        }
    } else {
        rc = kmyAllocateArea((nj_tex_flags & 0x100) ? 1 : 0, s->TextureSize, &s->pSurface);
    }
    if (rc == 3) kmyRequestCallback(3);
    return rc;
}

/* 8C05CD16: the texture system for a global index and bank: a manage entry for a palettised texture is found
   (or made) for it; the texture's own index is returned in *texmng_no; 1, 0 or -1 */
Sint32 njSearchTextureManageNum(Uint32 globalIndex, Uint32 bank, Uint32 nTextureType, Sint32 *texmng_no)
{
    Sint32 mng, idx;
    NJS_TEXMANAGE *m;

    mng = njSearchTexManage(globalIndex);
    if (njCheckPaletteType(nTextureType)) {
        if (mng < 0) {
            *texmng_no = -1;
            return 0;
        }
        idx = njSearchTexManageBank(globalIndex, bank);
        if (idx >= 0) {
            *texmng_no = idx;
            _nj_texmanage[idx].count++;
            _nj_texmanage[idx].texsys->count++;
            return 1;
        }
        idx = njGetTexManageNum(&m, 0);
        if (idx < 0) return -1;
        m->bank = bank;
        m->texsys = _nj_texmanage[mng].texsys;
        m->texsys->count++;
        m->count = 1;
        m->texflag = _nj_texmanage[mng].texflag;
        njSetTextureParamEx(m);
        *texmng_no = idx;
        return 1;
    }
    *texmng_no = mng;
    if (mng < 0) return 0;
    _nj_texmanage[mng].count++;
    _nj_texmanage[mng].texsys->count++;
    return 1;
}

/* 8C05CE34: a new texture system and manage entry for a global index, bank and header: the surface is made
   (njGetTexSurfaceEx); the entry's index is returned, or -1 */
Sint32 njSetTextureManageNum(Uint32 globalIndex, Uint32 bank, NJS_PVRHEADERDATA *pvrh)
{
    NJS_TEXMANAGE *m;
    NJS_TEXSYSTEM *s;
    Sint32 idx;

    idx = njGetTexManageNum(&m, &s);
    if (idx < 0) return -1;
    m->texsys = s;
    if (njGetTexSurfaceEx(m, pvrh) != 1) {
        m->texsys = 0;
        return -1;
    }
    if (globalIndex != -1) m->texsys->globalIndex = globalIndex;
    if (njCheckPaletteType(pvrh->nTextureType))
        m->bank = bank;
    else
        m->bank = -1;
    njSetTextureParamEx(m);
    m->count = 1;
    m->texsys->count = 1;
    _nj_tex_count++;
    return idx;
}

/* 8C05CEC2: texture n of the list points at manage entry mng, and is registered (BIT_21) */
void njLinkTexlist(NJS_TEXLIST *texlist, Sint32 tex_no, Sint32 texmng_no)
{
    NJS_TEXNAME *tn = &texlist->textures[tex_no];

    tn->texaddr = (Uint32)&_nj_texmanage[texmng_no];
    tn->attr |= NJD_TEXATTR_REGISTRATION;
}

/* 8C05CF36: the texture of manage entry texmng_no is loaded from pTexture; 1, or -1 with texerr 1 (no texture
   system) or 8 (the load failed) */
Sint32 njLoadTextureManageNum(Sint32 texmng_no, Sint8 *pTexture)
{
    NJS_TEXMANAGE *m = &_nj_texmanage[texmng_no];

    if (m->texsys == 0) {
        _nj_texerr_.texerr = 1;
        return -1;
    }
    if (njLoadTexturePart(&m->texsys->texsurface, pTexture, 0, m->texsys->texsurface.TextureSize) == 0)
        return 1;
    _nj_texerr_.texerr = 8;
    return -1;
}

/* 8C05CFA6: texture n of texlist is entered in the texture manager (its index in *texmng_no): 0 when it is new,
   1 when the manager has it already, -1 without memory */
Sint32 njEntryTextureManageNum(NJS_TEXLIST *texlist, Sint32 n, Uint32 globalIndex, Uint32 bank,
                               NJS_PVRHEADERDATA *pvrh, Sint32 *texmng_no)
{
    Sint32 rc;

    rc = njSearchTextureManageNum(globalIndex, bank, pvrh->nTextureType, texmng_no);
    if (rc == -1) return -1;
    if (rc == 0) {
        *texmng_no = njSetTextureManageNum(globalIndex, bank, pvrh);
        if (*texmng_no < 0) return -1;
        njLinkTexlist(texlist, n, *texmng_no);
        return 0;
    }
    if (rc == 1) {
        njLinkTexlist(texlist, n, *texmng_no);
        return 1;
    }
    return -1;
}

/* 8C05D050: the manage entries and the texture systems given to the texture manager (njInitTexManage,
   njInitTexSystem) */
void njInitTextureEx(NJS_TEXMANAGE *pmng, Int nmng, NJS_TEXSYSTEM *psys, Int nsys)
{
    njInitTexManage(pmng, nmng);
    njInitTexSystem(psys, nsys);
}

/* 8C05D06E: the current texture list is texlist; 1 */
Sint32 njSetTexture(NJS_TEXLIST *texlist)
{
    nj_tex_state->texlist = texlist;
    return 1;
}

/* 8C05D080: texture n of the current list is the current texture: its TSP and texture words are set; 1 */
Sint32 njSetTextureNum(Uint32 n)
{
    NJS_TEXMANAGE *m = (NJS_TEXMANAGE *)nj_tex_state->texlist->textures[n].texaddr;

    nj_tex_state->tsp = (nj_tex_state->tsp & 0xFFFFFFC0) | (m->tspparam & 0x3F);
    nj_tex_state->tcw = m->texparam;
    return 1;
}

/* 8C05D148: the texture error status is cleared (n and globalIndex -1, the rest 0) */
void njInitTextureErrStat(void)
{
    _nj_texerr_.n = -1;
    _nj_texerr_.globalIndex = -1;
    _nj_texerr_.texerr = 0;
    _nj_texerr_.gdstat = 0;
    _nj_texerr_.gderr = 0;
}
