/* nu_texfile.c: Njutil's reads of a file for textures (the SDK's nuTexFile.c, 8C07015C-8C0706CC): the file is read a
   block of sectors at a time into one buffer, and the bytes asked for are taken from the buffer as they are wanted
   (nuTexFreadReq waits for the GD-ROM through nuFReadStatus; nuTexFread asks until the bytes are all there) */
#include "sdk.h"
#include "nu_texfile.h"

/* 8C07015C: opens the file for the texture reads (its buffer at 0x8C13B2A0, 32-byte aligned) and reads its first
   block. 0; -1 if there is no such file, it is empty, or the read fails */
Sint32 nuTexFopen(const char *filename)
{
    DAT_8c13babc = (Sint8 *)((Uint32)0x8C13B2B7 & 0xFFFFFFE0);
    DAT_8c13bab8 = gdFsOpen(filename, 0);
    if (DAT_8c13bab8 == 0 || gdFsGetFileSize(DAT_8c13bab8, &DAT_8c0dab40) == 0) {
        DAT_8c11ef68 = 2;
        return -1;
    }
    DAT_8c0dab44 = (DAT_8c0dab40 + 0x7FF) >> 11;
    DAT_8c0dab48 = 0;
    DAT_8c0dab58 = 0;
    DAT_8c0dab54 = 0;
    DAT_8c13bac0 = -1;
    DAT_8c13bac4 = 0;
    DAT_8c13bac8 = 0;
    if (nuFReadRequestBuffer(0) >= 0) {
        DAT_8c0dab50 = 0;
        return 0;
    }
    return -1;
}

/* 8C07015C's partner: closes the file */
void nuTexFclose(void)
{
    gdFsClose(DAT_8c13bab8);
}

/* 8C0701DE: makes the block that holds sector 'sector' the buffer's, starting its read (unless it is there already).
   0 when it is there or the read has started; -1 for a sector outside the file or a read that failed */
Sint32 nuFReadRequestBuffer(Sint32 sector)
{
    Sint32 start, blk;

    if (sector >= DAT_8c0dab44 || sector < 0) return -1;
    blk = sector / DAT_8c0dab38;
    start = DAT_8c0dab38 * blk;
    if (start == DAT_8c13bac0) return 0;
    if (DAT_8c0dab38 + start < DAT_8c0dab44) {
        DAT_8c13bac4 = DAT_8c0dab38;
        DAT_8c13bac8 = DAT_8c0dab38 << 11;
    } else {
        DAT_8c13bac4 = DAT_8c0dab44 - start;
        DAT_8c13bac8 = DAT_8c0dab40 - (start << 11);
    }
    DAT_8c13bac0 = start;
    gdFsSeek(DAT_8c13bab8, start, 0);
    DAT_8c0dab54 = sector;
    if (gdFsReqRd32(DAT_8c13bab8, DAT_8c13bac4, DAT_8c13babc) < 0) {
        DAT_8c11ef6c = gdFsGetStat(DAT_8c13bab8);
        DAT_8c11ef70 = gdFsGetErrStat(DAT_8c13bab8);
        DAT_8c11ef68 = 5;
        return -1;
    }
    DAT_8c0dab50 = 2;
    DAT_8c0dab4c = 0;
    return 0;
}

/* 8C0702DE: reads 'size' bytes of sectors (a large read goes straight to the destination, if it is aligned and
   of 0x81F bytes or more) from 'sector'. 0 started; -1 for a sector outside the file or a failed read */
Sint32 nuFReadRequest(Sint32 sector, Sint32 size)
{
    if (size < 0x81F || ((Uint32)DAT_8c0dab60 & 0x1F) != 0)
        return nuFReadRequestBuffer(sector);
    if (sector >= DAT_8c0dab44 || sector < 0) return -1;
    if (DAT_8c0dab54 != sector) gdFsSeek(DAT_8c13bab8, sector, 0);
    DAT_8c0dab54 = sector;
    if (gdFsReqRd32(DAT_8c13bab8, size >> 11, DAT_8c0dab60) >= 0) {
        DAT_8c0dab4c = 1;
        DAT_8c0dab50 = 2;
        return 0;
    }
    DAT_8c11ef6c = gdFsGetStat(DAT_8c13bab8);
    DAT_8c11ef70 = gdFsGetErrStat(DAT_8c13bab8);
    DAT_8c11ef68 = 5;
    return -1;
}

/* 8C0703A8: looks at the GD-ROM's state while a read is on, and moves the state on: a read done (stat 1) gives 3
   (or 1 with bytes still to go, for a nuFReadRequest); a read that failed (stat 5) gives 4 */
void nuFReadStatus(void)
{
    Sint32 stat, n;

    if (DAT_8c0dab50 == 2) {
        stat = gdFsGetStat(DAT_8c13bab8);
        if (stat != 1) {
            if (stat == 5) DAT_8c0dab50 = 4;
            return;
        }
        if (DAT_8c0dab4c == 1) {
            n = gdFsGetNumRd(DAT_8c13bab8);
            DAT_8c0dab5c -= n;
            DAT_8c0dab58 += n;
            DAT_8c0dab60 += n;
            DAT_8c0dab50 = DAT_8c0dab5c < 1 ? 3 : 1;
            return;
        }
        DAT_8c0dab50 = 1;
    } else {
        if (DAT_8c0dab50 != 0) return;
        stat = gdFsGetStat(DAT_8c13bab8);
        if (stat != 1) {
            if (stat == 5) DAT_8c0dab50 = 4;
            return;
        }
        DAT_8c0dab50 = 3;
    }
    DAT_8c0dab48 = 0;
}

/* 8C070464: 1 if sector is in the buffer's block, -1 if not */
Sint32 nuFReadCheckBuffer(Sint32 sector)
{
    if (DAT_8c13bac0 < 0 || sector < DAT_8c13bac0 || sector > DAT_8c13bac4 + DAT_8c13bac0 - 1)
        return -1;
    return 1;
}

/* 8C070486: takes up to 'size' bytes of the file into buf: from the buffer where they are, and asking for the
   blocks that are not there. 1 when all are taken, 0 while waiting for the GD-ROM, -1 on an error, 3 when the
   reads are going on in the background (the state, for the caller to see) */
Sint32 nuTexFreadReq(void *buf, Sint32 size)
{
    Sint32 n;

    if (size == 0) return 1;
    nuFReadStatus();
    if (DAT_8c0dab50 == 2) return 0;
    if (DAT_8c0dab50 == 3) {
        DAT_8c0dab50 = 1;
        DAT_8c0dab5c = size;
        DAT_8c0dab60 = buf;
    } else if (DAT_8c0dab50 != 1) {
        if (DAT_8c0dab50 == 0) return 0;
        if (DAT_8c0dab50 == 4) {
            DAT_8c11ef6c = gdFsGetStat(DAT_8c13bab8);
            DAT_8c11ef70 = gdFsGetErrStat(DAT_8c13bab8);
            DAT_8c11ef68 = 5;
            return -1;
        }
        return DAT_8c0dab50;
    }
    while (DAT_8c0dab50 != 3) {
        if (DAT_8c0dab40 < DAT_8c0dab5c + DAT_8c0dab58)
            DAT_8c0dab5c = DAT_8c0dab40 - DAT_8c0dab58;
        DAT_8c0dab54 = DAT_8c0dab58 >> 11;
        DAT_8c0dab48 = DAT_8c0dab58 & 0x7FF;
        if (DAT_8c0dab54 > DAT_8c0dab44) {
            DAT_8c11ef6c = gdFsGetStat(DAT_8c13bab8);
            DAT_8c11ef70 = gdFsGetErrStat(DAT_8c13bab8);
            DAT_8c11ef68 = 5;
            return -1;
        }
        if (nuFReadCheckBuffer(DAT_8c0dab54) < 1)
            return nuFReadRequest(DAT_8c0dab54, DAT_8c0dab5c);
        if (DAT_8c0dab5c <= DAT_8c13bac8 - DAT_8c0dab48) {
            syMemCopy(DAT_8c0dab60, DAT_8c13babc + DAT_8c0dab48, DAT_8c0dab5c);
            DAT_8c0dab58 += DAT_8c0dab5c;
            DAT_8c0dab5c = 0;
            DAT_8c0dab60 = 0;
            DAT_8c0dab50 = 3;
            DAT_8c0dab54 = DAT_8c0dab58 >> 11;
            DAT_8c0dab48 = DAT_8c0dab58 & 0x7FF;
            if (DAT_8c0dab48 == 0 && DAT_8c0dab54 < DAT_8c0dab44) {
                nuFReadRequestBuffer(DAT_8c0dab54);
                DAT_8c0dab50 = 0;
            }
            return 1;
        }
        n = DAT_8c13bac8 - DAT_8c0dab48;
        syMemCopy(DAT_8c0dab60, DAT_8c13babc + DAT_8c0dab48, n);
        DAT_8c0dab58 += n;
        DAT_8c0dab60 += n;
        DAT_8c0dab5c -= n;
    }
    return 3;
}

/* 8C070672: nuTexFreadReq until the bytes are all taken (1), or it fails (-1) */
Sint32 nuTexFread(void *buf, Sint32 size)
{
    Sint32 r;

    r = 0;
    do {
        if (r != 0) return 1;
        r = nuTexFreadReq(buf, size);
    } while (r >= 0);
    return -1;
}

/* 8C0706A0: the position in the file: type 0 from the start (size), 1 from where it is (+size), 2 from the end */
void nuTexFseek(Sint32 size, Int type)
{
    if (type == 1) {
        DAT_8c0dab58 += size;
    } else if (type == 0) {
        DAT_8c0dab58 = size;
    } else if (type == 2) {
        DAT_8c0dab58 = DAT_8c0dab40 - size;
    }
}

/* 8C0706CC: reads a whole file into buf in one go (size: the buffer's bytes, which must hold its sectors). 1 when read;
   -1 with the error in DAT_8c11ef68: 2 no file, 7 the buffer is too small, 5 the read failed */
Sint32 nuTexFreadAll(const char *filename, void *buf, Int size)
{
    GDFS hn;
    Sint32 nsct;

    njInitTextureErrStat();
    hn = gdFsOpen(filename, 0);
    if (hn == 0) {
        DAT_8c11ef68 = 2;
        return -1;
    }
    gdFsGetFileSctSize(hn, &nsct);
    if (size >> 11 < nsct) {
        DAT_8c11ef68 = 7;
    } else {
        if (gdFsRead(hn, nsct, buf) == 0) {
            gdFsClose(hn);
            return 1;
        }
        DAT_8c11ef68 = 5;
    }
    gdFsClose(hn);
    return -1;
}
