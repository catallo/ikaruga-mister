/* nu_texture.c: Njutil's texture loaders: a texture of a texlist from a file, from memory, from a surface or from
   the system area (nuLoadTextureLN picks by the attribute), the whole list, and the PVM loader with its work
   buffer (nu_work_*, 8C13B250 and 8C13B254) */
#include "nu_texture.h"
#include <string.h>

#define NU_TEX_TYPE_MASK 0x5C000000        /* BIT_30, BIT_28, BIT_27, BIT_26: the attribute's type bits */
#define NU_ATTR_REGISTRATION 0x00200000    /* BIT_21: cleared when a load fails */
#define NU_ATTR_GLOBALINDEX 0x00800000     /* BIT_23 */
#define NU_ATTR_PALGLOBALINDEX 0x01000000  /* BIT_24 */

Sint8 *nu_work_base;                        /* 8C13B250 */
Sint8 *nu_work_pos;                         /* 8C13B254 */
Sint32 _nj_tex_count;                       /* 8C11EF58: the textures entered into the texture manager */

/* 8C06ECD0: a texture of the list (n), loaded by its type: file, memory, surface or system area */
Sint32 nuLoadTextureLN(NJS_TEXLIST *texlist, Sint32 n)
{
    Uint32 t = texlist->textures[n].attr & NU_TEX_TYPE_MASK;

    if (t == 0) return nuLoadFileTexture(texlist, n);
    if (t == 0x40000000) return nuLoadMemoryTexture(texlist, n);
    if (t == 0x4000000) return nuLoadSysAreaTexture(texlist, n);
    return nuLoadSurfaceTexture(texlist, n);      /* 0x8000000 and any other */
}

/* 8C06ED1C: a texture of the list (n) from its file: read in blocks of the texture buffer, each block given to
   the texture manager; the file is closed at the end */
Sint32 nuLoadFileTexture(NJS_TEXLIST *texlist, Sint32 n)
{
    Sint32 ret, nsect, chunks, count, mng, rc, r;
    GDFS fd;
    Int bufsize;
    Sint8 *buf, *P;
    Uint32 gi_chk, gi, bank, offset, size;
    NJS_PVRHEADERDATA pvrh;
    char path[32];
    NJS_TEXNAME *tn;

    njInitTextureErrStat();
    ret = njCheckAttrGlobalIndex(texlist, n, &gi_chk, &bank);
    if (ret) return ret;
    tn = &texlist->textures[n];
    njCheckFileName(path, tn->filename, ".PVR");
    fd = gdFsOpen(path, 0);
    if (fd == 0) {
        _nj_texerr_.texerr = 2;
        return -1;
    }
    gdFsGetFileSctSize(fd, &nsect);
    nuGetTextureBuffer(&buf, &bufsize);
    if (bufsize < 0) bufsize += 0x7FF;
    chunks = bufsize >> 11;
    count = (chunks < nsect) ? chunks : nsect;
    if (gdFsRead(fd, count, buf) != 0) {
        gdFsClose(fd);
        _nj_texerr_.gdstat = gdFsGetStat(fd);
        _nj_texerr_.gderr = gdFsGetErrStat(fd);
        _nj_texerr_.texerr = 5;
        return -1;
    }
    P = njLoadPvrHeader(&pvrh, &gi, buf);
    if (P == 0) {
        gdFsClose(fd);
        return -1;
    }
    if (gi_chk != (Uint32)-1) gi = gi_chk;
    r = njEntryTextureManageNum(texlist, n, gi, bank, &pvrh, &mng);
    if (r != 0) {
        gdFsClose(fd);
        return r;
    }
    offset = 0;
    size = ((Uint32)count << 11) - (Uint32)P + (Uint32)buf;
    for (;;) {
        rc = njLoadTexturePartManageNum(mng, P, offset, size);
        if (rc == -1) {
            njReleaseTextureManageNum(mng);
            tn->attr &= ~NU_ATTR_REGISTRATION;
            tn->texaddr = 0;
            gdFsClose(fd);
            _nj_texerr_.texerr = 8;
            return -1;
        }
        offset += size;
        nsect -= count;
        count = (chunks >= nsect) ? nsect : chunks;
        if (gdFsRead(fd, count, buf) != 0) {
            njReleaseTextureManageNum(mng);
            tn->attr &= ~NU_ATTR_REGISTRATION;
            tn->texaddr = 0;
            _nj_texerr_.gdstat = gdFsGetStat(fd);
            _nj_texerr_.gderr = gdFsGetErrStat(fd);
            _nj_texerr_.texerr = 5;
            gdFsClose(fd);
            return -1;
        }
        P = buf;
        size = (Uint32)count << 11;
        do {
            rc = njLoadTextureFinishDMA();
        } while (rc != 1);
        if (nsect <= 0) break;
    }
    gdFsClose(fd);
    return 1;
}

/* 8C06EF36: a texture of the list (n) from memory: its PVR header is at its name (or at what the name points to,
   or the name is a block with the header's fields in it) */
Sint32 nuLoadMemoryTexture(NJS_TEXLIST *texlist, Sint32 n)
{
    Sint32 rc, mng, r;
    Uint32 gi_chk, gi, bank;
    Sint8 *P;
    NJS_PVRHEADERDATA pvrh;
    NJS_TEXNAME *tn;

    njInitTextureErrStat();
    rc = njCheckAttrGlobalIndex(texlist, n, &gi_chk, &bank);
    if (rc) return rc;
    tn = &texlist->textures[n];
    P = njLoadPvrHeader(&pvrh, &gi, (Sint8 *)tn->filename);
    if (P == 0) {
        P = njLoadPvrHeader(&pvrh, &gi, *(Sint8 **)tn->filename);
        if (P == 0) {
            Sint8 *name = (Sint8 *)tn->filename;
            pvrh.nTextureType = *(Uint32 *)(name + 4);
            pvrh.nWidth = *(Uint16 *)(name + 16);
            pvrh.nHeight = *(Uint16 *)(name + 20);
            P = *(Sint8 **)name;
        }
    }
    if (gi_chk != (Uint32)-1) gi = gi_chk;
    r = njEntryTextureManageNum(texlist, n, gi, bank, &pvrh, &mng);
    if (r != 0) return r;
    if (njLoadTextureManageNum(mng, P) < 0) {
        njReleaseTextureManageNum(mng);
        tn->attr &= ~NU_ATTR_REGISTRATION;
        tn->texaddr = 0;
        return -1;
    }
    do {
        r = njLoadTextureFinishDMA();
    } while (r != 1);
    return 1;
}

/* 8C06F024: a texture of the list (n) from a surface: its header is taken from its name's block; its global
   index is the one given, or its surface's address when none */
Sint32 nuLoadSurfaceTexture(NJS_TEXLIST *texlist, Sint32 n)
{
    Sint32 rc, mng;
    Uint32 gi, bank, g;
    NJS_PVRHEADERDATA pvrh;
    NJS_TEXNAME *tn;
    Sint8 *name;

    njInitTextureErrStat();
    rc = njCheckAttrGlobalIndex(texlist, n, &gi, &bank);
    if (rc) return rc;
    tn = &texlist->textures[n];
    name = (Sint8 *)tn->filename;
    pvrh.nTextureType = *(Uint32 *)(name + 4);
    pvrh.nWidth = *(Uint16 *)(name + 16);
    pvrh.nHeight = *(Uint16 *)(name + 20);
    g = (gi == (Uint32)-1) ? (Uint32)tn->texaddr : gi;
    rc = njEntryTextureManageNum(texlist, n, g, bank, &pvrh, &mng);
    if (rc >= 0) return 1;
    tn->attr &= ~NU_ATTR_REGISTRATION;
    tn->texaddr = 0;
    return -1;
}

/* 8C06F0F4: a texture of the list (n) in the system area: its texture manager is found or made, and the texture
   linked to it */
Sint32 nuLoadSysAreaTexture(NJS_TEXLIST *texlist, Sint32 n)
{
    Sint32 rc, mng;
    Uint32 gi, bank, g;
    NJS_TEXMANAGE *pmng;
    NJS_TEXSYSTEM *psys;
    NJS_TEXNAME *tn;

    njInitTextureErrStat();
    rc = njCheckAttrGlobalIndex(texlist, n, &gi, &bank);
    if (rc) return rc;
    tn = &texlist->textures[n];
    g = (gi == (Uint32)-1) ? (Uint32)tn->texaddr : gi;
    rc = njSearchTextureManageNum(g, bank, 0, &mng);
    if (rc == -1) return -1;
    if (rc != 0) return 1;
    mng = njGetTexManageNum(&pmng, &psys);
    if (mng < 0) return -1;
    pmng->texsys = psys;
    if (g != (Uint32)-1) psys->globalIndex = g;
    _nj_tex_count++;
    njLinkTexlist(texlist, n, mng);
    return 1;
}

/* 8C06F196: every texture of the list loaded; -1 with the failing index (or 1 for an empty list) on error */
Sint32 nuLoadTexture(NJS_TEXLIST *texlist)
{
    Uint32 i;

    if (texlist->nbTexture == 0) {
        _nj_texerr_.texerr = 1;
        return -1;
    }
    for (i = 0; i < texlist->nbTexture; i++) {
        if (nuLoadTextureLN(texlist, i) < 0) {
            _nj_texerr_.n = i;
            return -1;
        }
    }
    return 1;
}

/* 8C06F1D8: a texture of the current texlist (n) */
Sint32 nuLoadTextureNum(Uint32 n)
{
    return nuLoadTextureLN(njGetCurrentTexList(), n);
}

/* 8C06F218: the work buffer starts at p, and its position is there too */
void nu_work_set(Sint8 *p)
{
    nu_work_base = p;
    nu_work_pos = p;
}

/* 8C06F224: n bytes of the work buffer taken: the position before them is returned */
Sint8 *nu_work_alloc(Sint32 n)
{
    Sint8 *old = nu_work_pos;

    nu_work_pos = old + n;
    return old;
}

/* 8C06F230: the position moved by n: from the buffer's start (mode 0), or from the position (mode 1); other modes
   leave it */
void nu_work_seek(Sint32 n, Uint32 mode)
{
    Sint8 *from;

    if (mode == 1) from = nu_work_pos;
    else if (mode == 0) from = nu_work_base;
    else return;
    nu_work_pos = from + n;
}

/* 8C06F250: two bytes copied */
void nu_copy2(Uint8 *dst, const Uint8 *src)
{
    dst[0] = src[0];
    dst[1] = src[1];
}

/* 8C06F25C: four bytes copied */
void nu_copy4(Uint8 *dst, const Uint8 *src)
{
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    dst[3] = src[3];
}

/* 8C06F274: the texlist's entries from a PVM's: each is size bytes in the work buffer, its first word the entry's
   number, then (by the PVM's flags) its name, category, info, global index and bank */
void nuSetTexListToPvmM(NJS_TEXLIST *texlist, Sint32 size, NUS_PVM_PVMH_HEAD *pvmh)
{
    Uint16 flags = (Uint16)pvmh->pvmstatus;
    Sint32 count = pvmh->entrycount;
    NJS_TEXNAME *tn = texlist->textures;
    Uint8 tmp[2];
    Uint8 *q;
    Uint32 a;
    Sint32 i, len;

    for (i = 0; i < count; i++, tn++) {
        q = (Uint8 *)nu_work_alloc(size);
        nu_copy2(tmp, q);
        tn->attr = (tn->attr & 0xFFFF0000) | (Uint32)(tmp[0] | (tmp[1] << 8));
        q += 2;
        if (flags & 1) {
            len = (Sint32)strlen((const char *)q);
            if (len > 0) syMemCopy(tn->filename, q, len);
            q += 28;
        }
        if (flags & 2) q += 2;
        if (flags & 4) q += 2;
        a = tn->attr;
        if (!(a & NU_ATTR_GLOBALINDEX) && !(a & NU_ATTR_PALGLOBALINDEX)) {
            if (flags & 0x400) {
                if (flags & 8) {
                    nu_copy4((Uint8 *)&tn->texaddr, q);
                    tn->attr |= NU_ATTR_PALGLOBALINDEX;
                }
            } else if (flags & 8) {
                nu_copy4((Uint8 *)&tn->texaddr, q);
                tn->attr |= NU_ATTR_GLOBALINDEX;
            }
        }
    }
}

/* 8C06F36A: the size of a PVM entry, from its PVMH's flags */
Sint32 nu_pvm_size(Uint32 flags)
{
    Uint32 f = flags & 0xFFFF;
    Sint32 n = (f & 1) ? 30 : 2;

    if (f & 2) n += 2;
    if (f & 4) n += 2;
    if (f & 8) n += 4;
    if (f & 0x400) n += 2;
    return n;
}

/* 8C06F39A: the work buffer's position moved on to the PVRT chunk of the PVM (its tag left there), past the
   chunks of other kinds; palettes are set up on the way */
void nuSearchPvrChunkM(void)
{
    Uint32 *tagp;
    NUS_PALETTE_HEADR *ph;
    Sint32 size;
    Sint8 *data;

    do {
        tagp = (Uint32 *)nu_work_alloc(4);
        if (*tagp == 0x54525650) {                  /* 'TRVP': the PVRT chunk: back to its tag */
            nu_work_seek(-4, 1);
        } else if (*tagp == 0x4C505650) {           /* 'LPVP': a palette */
            ph = (NUS_PALETTE_HEADR *)nu_work_alloc(12);
            njSetPaletteBank((Uint16)ph->mode);
            size = (ph->bank == 6) ? 4 : 2;
            data = nu_work_alloc(ph->entrycount * size);
            nu_work_seek(ph->nextptr - ph->entrycount * size - 8, 1);
            njSetPaletteMode((Uint16)ph->mode);
            njSetPaletteData(ph->bank * 16 + ph->entryoffset, ph->entrycount, data);
        } else {                                    /* any other chunk: skip it by its next pointer */
            Sint32 *next = (Sint32 *)nu_work_alloc(4);
            nu_work_seek(*next, 1);
        }
    } while (*tagp != 0x54525650);
}

/* 8C06F47E: a texture list from a PVM in memory: its entries' names and textures are set up, and each texture
   loaded into the texture manager; 1 when all are loaded, -1 on error with _nj_texerr_ saying which */
Sint32 nuLoadTexturePvmMemory(Sint8 *pTexture, NJS_TEXLIST *texlist)
{
    Sint32 i, j, count, ret, mng, rc;
    Uint32 gi, bank;
    NUS_PVM_PVMH_HEAD *pvmh;
    NUS_PVR_PVRT_HEAD *pvrt;
    Sint8 *P;

    njInitTextureErrStat();
    if (pTexture == 0) {
        _nj_texerr_.texerr = 1;
        return -1;
    }
    nu_work_set(pTexture);
    pvmh = (NUS_PVM_PVMH_HEAD *)nu_work_alloc(12);
    if (pvmh->chunk != 0x484D5650) {                /* 'HMVP' */
        _nj_texerr_.texerr = 4;
        return -1;
    }
    texlist->nbTexture = (Uint32)(Sint32)pvmh->entrycount;
    nuSetTexListToPvmM(texlist, nu_pvm_size((Uint16)pvmh->pvmstatus), pvmh);
    nu_work_seek(pvmh->nextptr + 8, 0);
    nuSearchPvrChunkM();
    count = (Sint32)texlist->nbTexture;
    for (i = 0; i < count; i++) {
        j = 0;
        if (count > 0) {
            do {
                if ((Sint32)(Uint16)texlist->textures[j].attr == i) break;
                j++;
            } while (j < count);
        }
        ret = njCheckAttrGlobalIndex(texlist, j, &gi, &bank);
        if (ret == -1) {
            _nj_texerr_.texerr = 7;
            return -1;
        }
        pvrt = (NUS_PVR_PVRT_HEAD *)nu_work_alloc(16);
        if (pvrt->chunk != 0x54525650) {            /* 'TRVP' */
            _nj_texerr_.texerr = 4;
            return -1;
        }
        P = nu_work_alloc(pvrt->nextptr - 8);
        if (ret != 0) continue;
        rc = njEntryTextureManageNum(texlist, j, gi, bank, &pvrt->data, &mng);
        if (rc == -1) {
            _nj_texerr_.texerr = 6;
            return -1;
        }
        if (rc != 0) continue;
        if (njLoadTextureManageNum(mng, P) == -1) {
            njReleaseTextureManageNum(mng);
            texlist->textures[j].attr &= ~NU_ATTR_REGISTRATION;
            texlist->textures[j].texaddr = 0;
            return -1;
        }
        do {
            rc = njLoadTextureFinishDMA();
        } while (rc != 1);
    }
    return 1;
}
