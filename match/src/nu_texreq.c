/* nu_texreq.c: Njutil's texture requests. nuLoadTextureReq loads the list's textures one per call: nuLoadTextureReqLN
   runs the state at nu_texreq_mode (the table nu_texreq_tab) until a state gives control back, and each state goes on
   to the next (start, file open, read, wait for the read, header, the manage entry, the part load, wait for DMA);
   nuLoadTextureReqStop cancels one under way */
#include "nu_texreq.h"

#define NU_TEX_MEMORY 0x40000000           /* BIT_30: the texture is in memory, not a file */
#define NU_ATTR_REGISTRATION 0x00200000    /* BIT_21: cleared when a load fails */

/* 8C06F5F8: the next texture of the list (nu_texreq_index), one call's worth; 1 when the last is loaded, -1 on
   error, 0 while it goes on */
Sint32 nuLoadTextureReq(NJS_TEXLIST *texlist)
{
    Sint32 ret;

    nu_texreq_ret = ret = nuLoadTextureReqLN(texlist, nu_texreq_index);
    if (ret == -1) {
        nu_texreq_index = 0;
        return -1;
    }
    if (ret == 1) {
        if ((Uint32)texlist->nbTexture - 1U <= (Uint32)nu_texreq_index) {
            nu_texreq_index = 0;
            return 1;
        }
        nu_texreq_index++;
    } else if (ret != 0) {
        return ret;
    }
    return 0;
}

/* 8C06F652: a texture of the list (n): starts its request when none is under way, then runs the states from the
   mode until one gives control back; returns what the last gave */
Sint32 nuLoadTextureReqLN(NJS_TEXLIST *texlist, Sint32 n)
{
    Sint32 ret;

    if (nu_texreq_mode == 0) {
        njInitTextureErrStat();
        nu_texreq_list = texlist;
        nu_texreq_tex = &texlist->textures[n];
        nu_texreq_n = n;
        nu_texreq_keep = 1;
        nu_texreq_mode = 1;
    }
    do {
        nu_texreq_fn = nu_texreq_tab[nu_texreq_mode];
        ret = (*nu_texreq_fn)();
    } while (nu_texreq_more != 0);
    return ret;
}

/* 8C06F6C2: state 1: the texture's index in the manage entries (njCheckAttrGlobalIndex): already there is done,
   no index is an error; a memory texture (bit 30 of its attr) goes to the memory header, a file to the file open */
Sint32 nuLoadTextureReqStart(void)
{
    Sint32 rc;

    rc = njCheckAttrGlobalIndex(nu_texreq_list, nu_texreq_n, &nu_texreq_gi, &nu_texreq_bank);
    if (rc == 1) {
        nu_texreq_more = 0;
        nu_texreq_mode = 0;
        return 1;
    }
    if (rc == -1) {
        nu_texreq_more = nu_texreq_halt;
        nu_texreq_mode = 0;
        _nj_texerr_.n = nu_texreq_n;
        _nj_texerr_.texerr = 7;
        return -1;
    }
    if (nu_texreq_tex->attr & NU_TEX_MEMORY) {
        nu_texreq_mode = 6;
        nu_texreq_mem = 1;
    } else {
        nu_texreq_mode = 2;
        nu_texreq_mem = 0;
    }
    nu_texreq_more = 1;
    return 0;
}

/* 8C06F77C: state 2: the texture's file (its name with .PVR) is opened; its size in sectors, and the texture
   buffer's, set the blocks read */
Sint32 nuLoadTextureReqFileOpen(void)
{
    char path[36];
    Int bufsize;

    njCheckFileName(path, nu_texreq_tex->filename, ".PVR");
    nu_texreq_fd = gdFsOpen(path, 0);
    if (nu_texreq_fd == 0) {
        nu_texreq_more = nu_texreq_halt;
        nu_texreq_mode = 0;
        _nj_texerr_.n = nu_texreq_n;
        _nj_texerr_.texerr = 2;
        return -1;
    }
    gdFsGetFileSctSize(nu_texreq_fd, &nu_texreq_sectors);
    nuGetTextureBuffer(&nu_texreq_buf, &nu_texreq_bufsize);
    bufsize = nu_texreq_bufsize;
    if (bufsize < 0) bufsize += 0x7FF;
    nu_texreq_chunk = bufsize >> 11;
    nu_texreq_left = nu_texreq_sectors;
    nu_texreq_offset = 0;
    nu_texreq_mode = 3;
    nu_texreq_more = nu_texreq_keep;
    return 0;
}

/* 8C06F80E: state 3: the next block of sectors (the buffer's, or what is left) is asked for (gdFsReqRd32); a failed
   request closes the file and fails the load */
Sint32 nuLoadTextureReqFileRead(void)
{
    Sint32 count, rc;

    count = (nu_texreq_chunk < nu_texreq_left) ? nu_texreq_chunk : nu_texreq_left;
    nu_texreq_p = nu_texreq_buf;
    rc = gdFsReqRd32(nu_texreq_fd, count, nu_texreq_buf);
    if (rc < 0) {
        _nj_texerr_.gdstat = gdFsGetStat(nu_texreq_fd);
        _nj_texerr_.gderr = gdFsGetErrStat(nu_texreq_fd);
        gdFsClose(nu_texreq_fd);
        nu_texreq_more = nu_texreq_halt;
        nu_texreq_mode = 0;
        _nj_texerr_.n = nu_texreq_n;
        _nj_texerr_.texerr = 5;
        return -1;
    }
    nu_texreq_left -= count;
    nu_texreq_size = (Uint32)count << 11;
    nu_texreq_mode = 4;
    nu_texreq_more = nu_texreq_keep;
    nu_texreq_stat_try = 0;
    return 0;
}

/* 8C06F908: state 4: the read's status (gdFsGetStat): read through, the block is in the buffer, so the header (the
   first block) or the part load goes on; still reading is looked at again on the next call (1000 times at most);
   a failed read closes the file */
Sint32 nuLoadTextureReqFileReadWait(void)
{
    Sint32 stat;

    stat = gdFsGetStat(nu_texreq_fd);
    if (stat == 1) {
        nu_texreq_mode = (nu_texreq_offset == 0) ? 5 : 8;
        nu_texreq_more = nu_texreq_keep;
    } else if (stat == 2 || stat == 0 || stat == 3 || stat == 4) {
        nu_texreq_stat_try++;
        if (nu_texreq_stat_try > 1000) {
            _nj_texerr_.gdstat = gdFsGetStat(nu_texreq_fd);
            _nj_texerr_.gderr = gdFsGetErrStat(nu_texreq_fd);
            gdFsClose(nu_texreq_fd);
            nu_texreq_more = nu_texreq_halt;
            _nj_texerr_.n = nu_texreq_n;
            _nj_texerr_.texerr = 5;
            nu_texreq_mode = 0;
            return -1;
        }
        nu_texreq_mode = 4;
        nu_texreq_more = nu_texreq_halt;
    } else if (stat == 5) {
        _nj_texerr_.gdstat = gdFsGetStat(nu_texreq_fd);
        _nj_texerr_.gderr = gdFsGetErrStat(nu_texreq_fd);
        gdFsClose(nu_texreq_fd);
        nu_texreq_more = nu_texreq_halt;
        _nj_texerr_.n = nu_texreq_n;
        _nj_texerr_.texerr = 5;
        nu_texreq_mode = 0;
        return -1;
    }
    return 0;
}

/* 8C06FA0C: state 5: the texture's header is read from the block (njLoadPvrHeader), its size less the header, its
   global index from the header's or the user's (counting down); then the surface is looked for (state 7) */
Sint32 nuLoadTextureReqFileHeader(void)
{
    Uint32 gi;
    Sint8 *p;

    p = njLoadPvrHeader(&nu_texreq_pvrh, &gi, nu_texreq_p);
    if (p == 0) {
        gdFsClose(nu_texreq_fd);
        nu_texreq_more = nu_texreq_halt;
        nu_texreq_mode = 0;
        _nj_texerr_.n = nu_texreq_n;
        _nj_texerr_.texerr = 4;
        return -1;
    }
    nu_texreq_size -= (Uint32)(p - nu_texreq_p);
    nu_texreq_p = p;
    if (nu_texreq_gi == 0xFFFFFFFF) {
        if (gi == 0xFFFFFFFF) {
            nu_texreq_gi = _nj_user_globalIndex;
            _nj_user_globalIndex--;
        } else {
            nu_texreq_gi = gi;
        }
    }
    nu_texreq_mode = 7;
    nu_texreq_more = nu_texreq_keep;
    return 0;
}

/* 8C06FA9A: state 6: a memory texture's header: its name is the header's address (or the header's address is the
   name's first word, or the name is the header's fields), then as the file header; its size from the header */
Sint32 nuLoadTextureReqMemoryHeader(void)
{
    Uint32 gi;
    Sint8 *p, *blk;

    p = njLoadPvrHeader(&nu_texreq_pvrh, &gi, (Sint8 *)nu_texreq_tex->filename);
    if (p == 0) {
        p = njLoadPvrHeader(&nu_texreq_pvrh, &gi, *(Sint8 **)nu_texreq_tex->filename);
        if (p == 0) {
            blk = (Sint8 *)nu_texreq_tex->filename;
            nu_texreq_pvrh.nTextureType = *(Uint32 *)(blk + 4);
            nu_texreq_pvrh.nWidth = *(Uint16 *)(blk + 16);
            nu_texreq_pvrh.nHeight = *(Uint16 *)(blk + 20);
            p = *(Sint8 **)blk;
        }
    }
    nu_texreq_p = p;
    if (nu_texreq_gi == 0xFFFFFFFF) {
        if (gi == 0xFFFFFFFF) {
            nu_texreq_gi = _nj_user_globalIndex;
            _nj_user_globalIndex--;
        } else {
            nu_texreq_gi = gi;
        }
    }
    nu_texreq_offset = 0;
    nu_texreq_left = 0;
    nu_texreq_size = njCalcTextureSize2(&nu_texreq_pvrh);
    nu_texreq_mode = 7;
    nu_texreq_more = nu_texreq_keep;
    return 0;
}

/* 8C06FB38: state 7: the texture's manage entry is made (njEntryTextureManageNum): 1 when it was already there
   (the file closed), 0 to go on to the load (state 8), -1 on error; any other value is given back as it is */
Sint32 nuLoadTextureReqGetSurface(void)
{
    Sint32 rc;

    rc = njEntryTextureManageNum(nu_texreq_list, nu_texreq_n, nu_texreq_gi, nu_texreq_bank, &nu_texreq_pvrh,
                                 &nu_texreq_mng);
    if (rc == 1) {
        if (nu_texreq_mem == 0) gdFsClose(nu_texreq_fd);
        nu_texreq_mode = 0;
        nu_texreq_more = nu_texreq_halt;
        return 1;
    }
    if (rc == 0) {
        nu_texreq_mode = 8;
        nu_texreq_more = nu_texreq_keep;
        return 0;
    }
    if (rc == -1) {
        if (nu_texreq_mem == 0) gdFsClose(nu_texreq_fd);
        nu_texreq_more = nu_texreq_halt;
        nu_texreq_mode = 0;
        _nj_texerr_.n = nu_texreq_n;
        _nj_texerr_.texerr = 4;
        return -1;
    }
    return rc;
}

/* 8C06FC28: state 8: the block (from the offset, of the size) is loaded into the manage entry's surface
   (njLoadTexturePart); the offset moves on, and the DMA is waited for (state 9); an error takes the texture's
   registration away */
Sint32 nuLoadTextureReqLoad(void)
{
    Sint32 rc;
    NJS_TEXNAME *tn;

    rc = njLoadTexturePart(&_nj_texmanage[nu_texreq_mng].texsys->texsurface, nu_texreq_p, nu_texreq_offset,
                           nu_texreq_size);
    if (rc == -1) {
        njReleaseTextureManageNum(nu_texreq_mng);
        tn = &nu_texreq_list->textures[nu_texreq_n];
        tn->attr &= ~NU_ATTR_REGISTRATION;
        tn->texaddr = 0;
        if (nu_texreq_mem == 0) gdFsClose(nu_texreq_fd);
        nu_texreq_more = nu_texreq_halt;
        nu_texreq_mode = 0;
        _nj_texerr_.n = nu_texreq_n;
        _nj_texerr_.texerr = 8;
        return -1;
    }
    nu_texreq_offset += nu_texreq_size;
    nu_texreq_dma_try = 0;
    nu_texreq_mode = 9;
    nu_texreq_more = nu_texreq_keep;
    return 0;
}

/* 8C06FCE2: state 9: the load's DMA is checked (njLoadTextureFinishDMA): done with blocks left goes back to the
   file read (state 3); done with none is the end (1, the file closed); not done again later, and after 10 checks
   the load fails (the registration taken away) */
Sint32 nuLoadTextureReqLoadWaitDma(void)
{
    Sint32 rc;
    NJS_TEXNAME *tn;

    nu_texreq_more = nu_texreq_halt;
    rc = njLoadTextureFinishDMA();
    if (rc == 1) {
        nu_texreq_dma_try = 0;
        if (nu_texreq_left > 0) {
            nu_texreq_mode = 3;
            return 0;
        }
        if (nu_texreq_mem == 0) gdFsClose(nu_texreq_fd);
        nu_texreq_mode = 0;
        return 1;
    }
    nu_texreq_dma_try++;
    if (nu_texreq_dma_try > 10) {
        njReleaseTextureManageNum(nu_texreq_mng);
        tn = &nu_texreq_list->textures[nu_texreq_n];
        tn->attr &= ~NU_ATTR_REGISTRATION;
        tn->texaddr = 0;
        if (nu_texreq_mem == 0) gdFsClose(nu_texreq_fd);
        nu_texreq_more = nu_texreq_halt;
        _nj_texerr_.n = nu_texreq_n;
        _nj_texerr_.texerr = 1;
        nu_texreq_mode = 0;
        return -1;
    }
    return 0;
}

/* 8C06FD9E: the request's state (nu_texreq_mode) */
Sint32 nuGetLoadTextureReqMode(void)
{
    return nu_texreq_mode;
}

/* 8C06FDA4: the request under way is cancelled: its index back to 0, the file stopped and closed when a read is
   pending (state 9); 1 when it is done, -1 if stopping the read failed */
Sint32 nuLoadTextureReqStop(void)
{
    Sint32 rc;

    njInitTextureErrStat();
    nu_texreq_index = 0;
    if (nu_texreq_mode == 9) {
        nu_texreq_mode = 0;
        rc = gdFsStopRd(nu_texreq_fd);
        gdFsClose(nu_texreq_fd);
        if (rc != 0) {
            _nj_texerr_.n = nu_texreq_n;
            _nj_texerr_.texerr = 1;
            _nj_texerr_.gderr = rc;
            nu_texreq_mode = 0;
            return -1;
        }
    }
    nu_texreq_mode = 0;
    return 1;
}
