/* gd_ci.c: the GD-ROM library's CI layer (Sega's gdci.obj): the game's calls to the file system (gdFs*) through
   a table of eight open files at DAT_8c117208, the files of the current directory, and the error reports (the
   message is built by FUN_8c021984, and FUN_8c02192e calls the error function set by gdCiEntryErrFunc).
   Some of the gdFs* calls leave out arguments the routine was given: gdCiSeek, gdCiReqRd and gdCiGetFileSizeEx
   pass on the caller's r5 and r6 as they came in (the listing has no move into them), so they take them here. */
#include "gd_ci.h"

/* 8C02149A gdCiExecServer: looks at the first word of each of the table's eight entries, and does nothing else */
void gdCiExecServer(void)
{
    GdCiEntry *p;

    for (p = (GdCiEntry *)DAT_8c117208; p < (GdCiEntry *)DAT_8c117268; p++) {
        (void)(p->used == 1);
    }
}

/* 8C0214B4 gdCiEntryErrFunc: sets the error function and its object, each when given (not 0) */
void gdCiEntryErrFunc(GdCiErrFunc errfunc, void *obj)
{
    if (errfunc != 0) {
        DAT_8c0d80c0 = errfunc;
    }
    if (obj != 0) {
        DAT_8c0d80c4 = obj;
    }
}

/* 8C0214C8 gdCiGetFileSizeEx: the size of a file, opened and closed here: 0 for no name or when the size cannot be
   had (and the error is reported) */
Sint32 gdCiGetFileSizeEx(const char *name, GDFS_DIRREC dirrec)
{
    GDFS hn;
    Sint32 size;

    if (name == 0) {
        FUN_8c021984(DAT_8c0d5afc, DAT_8c0d8174, 1);
        FUN_8c02192e(0);
        return 0;
    }
    hn = gdFsOpen(name, dirrec);
    if (gdFsGetFileSize(hn, &size) == 0) {
        FUN_8c021984(DAT_8c0d5afc, DAT_8c0d8134, 2);
        size = 0;
    }
    gdFsClose(hn);
    return size;
}

/* 8C021518 gdCiGetFileSize: the size of the named file, from its directory entry (0 when it is not there, and the
   error is reported unless the library is busy) */
Sint32 gdCiGetFileSize(const char *name)
{
    GDFS_DIRINFO info;
    Sint32 err;

    if (name == 0) {
        FUN_8c021984(DAT_8c0d5b10, DAT_8c0d8174, 1);
        FUN_8c02192e(0);
    } else {
        err = gdFsGetDirInfo(name, &info);
        if (err == 0) {
            return info.fsize;
        }
        if (err != -13) {
            if (err == -8) {
                FUN_8c021984(DAT_8c0d5b10, DAT_8c0d8134, 2);
            } else {
                FUN_8c021984(DAT_8c0d5b10, DAT_8c0d817c, 3);
            }
            FUN_8c02192e(0);
        }
    }
    return 0;
}

/* 8C021576 gdCiOpen: opens the named file (in the directory given) into a free entry of the table, and returns the
   entry; 0 with the error reported when there is no name, the flag is set, there is no free entry or it will not open */
GdCiEntry *gdCiOpen(const char *name, GDFS_DIRREC dirrec, Sint32 flag)
{
    GdCiEntry *e;
    GDFS hn;

    if (name == 0) {
        FUN_8c021984(DAT_8c0d5b24, DAT_8c0d8174, 1);
    } else if (flag != 0) {
        FUN_8c021984(DAT_8c0d5b24, DAT_8c0d8144, 2);
    } else {
        e = FUN_8c021902();
        if (e == 0) {
            FUN_8c021984(DAT_8c0d5b24, DAT_8c0d814c, 3);
        } else {
            hn = gdFsOpen(name, dirrec);
            if (hn != 0) {
                e->used = 1;
                e->hn = hn;
                e->state = 0;
                return e;
            }
            FUN_8c021924(e);
            FUN_8c021984(DAT_8c0d5b24, DAT_8c0d8134, 4);
        }
    }
    FUN_8c02192e(0);
    return 0;
}

/* 8C021602 gdCiClose: stops the entry's read if one is going, closes its file and frees the entry */
void gdCiClose(GdCiEntry *e)
{
    if (e->state != 0) {
        gdCiStopTr(e);
    }
    gdFsClose(e->hn);
    FUN_8c021924(e);
}

/* 8C021620 gdCiSeek: seeks the entry's file (gdFsSeek with the caller's sector and type, which it passes on), reports
   a failure other than busy, and returns where the file is now (gdCiTell) */
Sint32 gdCiSeek(GdCiEntry *e, Sint32 sctno, Sint32 type)
{
    Sint32 err;

    err = gdFsSeek(e->hn, sctno, type);
    if (err != 0 && err != -13) {
        FUN_8c021984(DAT_8c0d5b30, DAT_8c0d8154, 1);
        FUN_8c02192e(e);
    }
    return gdCiTell(e);
}

/* 8C021652 gdCiTell: where the entry's file is (gdFsTell) */
Sint32 gdCiTell(GdCiEntry *e)
{
    return gdFsTell(e->hn);
}

/* 8C0216AC gdCiReqRd: asks for the next read of the entry's file (gdFsReqRd32 with the caller's sector count and
   buffer, which it passes on); the entry's state becomes 2 when the request is made. 0 when it is not made. */
Sint32 gdCiReqRd(GdCiEntry *e, Sint32 nsct, void *buf)
{
    Sint32 r;

    r = gdFsReqRd32(e->hn, nsct, buf);
    if (r >= 0) {
        e->state = 2;
        return r;
    }
    if (r != -13) {
        FUN_8c021984(DAT_8c0d5b3c, DAT_8c0d815c, 1);
        FUN_8c02192e(e);
    }
    return 0;
}

/* 8C0216E4 gdCiStopTr: stops the entry's read, and its state is 0 */
void gdCiStopTr(GdCiEntry *e)
{
    gdFsStopRd(e->hn);
    e->state = 0;
}

/* 8C0216FA gdCiGetStat: the entry's state, from the file system's stat: 1 when a read ended, 3 when it is busy;
   the state is kept when the stat is 2 (reading) or another value */
Sint32 gdCiGetStat(GdCiEntry *e)
{
    Sint32 st;

    st = gdFsGetStat(e->hn);
    if (st != 2) {
        if (st == 1) {
            e->state = 1;
        } else if (st == 5) {
            e->state = 3;
        }
    }
    return e->state;
}

/* 8C02172E gdCiGetSctLen: the length of a sector, 2048 bytes */
Sint32 gdCiGetSctLen(void)
{
    return 0x800;
}

/* 8C021734 gdCiGetNumTr: the number of reads of the entry's file so far (gdFsGetNumRd) */
Sint32 gdCiGetNumTr(GdCiEntry *e)
{
    return gdFsGetNumRd(e->hn);
}

/* 8C021740 gdCiChangeDir: changes the directory to the named one; -1 with the error reported when it fails */
Sint32 gdCiChangeDir(const char *name)
{
    if (name == 0) {
        FUN_8c021984(DAT_8c0d5b48, DAT_8c0d8164, 1);
    } else {
        if (gdFsChangeDir(name) == 0) {
            return 0;
        }
        FUN_8c021984(DAT_8c0d5b48, DAT_8c0d816c, 2);
    }
    FUN_8c02192e(0);
    return -1;
}

/* 8C021774 gdCiGetNumFiles: how many entries of the current directory are files (not directories) */
Sint32 gdCiGetNumFiles(void)
{
    GDFS_DIRREC dir;
    Sint32 i;
    Sint32 n;

    dir = ((GDFS_WORK *)gdCiGetGdfsWork())->curdir;
    n = 0;
    for (i = 0; i < dir->dir_num; i++) {
        if ((dir->dirrec_tbl[i].flag & 2) == 0) {
            n++;
        }
    }
    return n;
}

/* 8C0217D8 gdCiIsExistFile: 1 when the named file is in the file system, 0 when not (the error is reported unless
   it is "not found" for busy) */
Sint32 gdCiIsExistFile(const char *name)
{
    GDFS_DIRINFO info;
    Sint32 err;

    if (name == 0) {
        FUN_8c021984(DAT_8c0d5b58, DAT_8c0d8174, 1);
        FUN_8c02192e(0);
        return 0;
    }
    err = gdFsGetDirInfo(name, &info);
    if (err == 0) {
        return 1;
    }
    if (err != -13) {
        if (err == -8) {
            FUN_8c021984(DAT_8c0d5b58, DAT_8c0d8134, 2);
        } else {
            FUN_8c021984(DAT_8c0d5b58, DAT_8c0d817c, 3);
        }
        FUN_8c02192e(0);
    }
    return 0;
}

/* 8C021836 gdCiLoadDirInfo: copies the current directory's files (up to max of them, not the directories) into the
   array out, each record with its name and size; returns how many were copied. 0 with the error reported when out
   is null (the message) or max is 0 */
Sint32 gdCiLoadDirInfo(GdCiFileInfo *out, Sint32 max)
{
    GDFS_DIRREC dir;
    GdCiFileInfo *f;
    Sint32 i;
    Sint32 n;
    Sint32 len;

    if (out == 0) {
        FUN_8c021984(DAT_8c0d5b6c, DAT_8c0d8144, 1);
    } else if (max == 0) {
        FUN_8c021984(DAT_8c0d5b6c, DAT_8c0d8184, 2);
    } else {
        dir = ((GDFS_WORK *)gdCiGetGdfsWork())->curdir;
        n = 0;
        i = 0;
        for (;;) {
            if (dir->dir_num <= i) {
                return n;
            }
            if ((dir->dirrec_tbl[i].flag & 2) == 0) {
                f = &out[n];
                memset(f->name, 0, 0x21);
                len = strlen(dir->dirrec_tbl[i].fname);
                memcpy(f->name, dir->dirrec_tbl[i].fname, len);
                n++;
                f->size = dir->dirrec_tbl[i].fsize;
                if (max <= n) {
                    return n;
                }
            }
            i++;
        }
    }
    FUN_8c02192e(0);
    return 0;
}

/* 8C0218FC gdCiGetMaxByteRate: the largest byte rate the drive gives, 0x1CCCCC bytes a second */
Sint32 gdCiGetMaxByteRate(void)
{
    return 0x1CCCCC;
}
