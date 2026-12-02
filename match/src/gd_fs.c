/* gd_fs.c: the GD-ROM file system's handle routines (Sega's gdfshn_ and gdfsif_): the position of an open file,
   its read count and error, and the library's own two: gdFsReMount and gdFsFinish, which call through the
   interface table at DAT_8c0d81a8 (gd_fs.h). A handle is Sega's GDFS_HANDLE (sg_gd.h): used at +0x4C, its
   sector count at +0x10, the position at +0x14, the reads done at +0x18, the error at +0x52. */
#include "gd_fs.h"

/* 8C022F66 gdFsSeek: moves the file's position (in sectors) to sctno: from the start (type 0), from the position
   (1) or from the end (2). -10 for no open handle, -16 for another type, -17 for a position outside the file. */
Sint32 gdFsSeek(GDFS gdfs, Sint32 sctno, Sint32 type)
{
    Sint32 pos;

    if (gdfs == 0 || gdfs->used == 0) {
        return -10;
    }
    if (type == 0) {
        pos = sctno;
    } else if (type == 1) {
        pos = gdfs->ofs + sctno;
    } else if (type == 2) {
        pos = sctno + gdfs->fsctsize;
    } else {
        return -16;
    }
    if (pos < 0 || pos > gdfs->fsctsize) {
        return -17;
    }
    gdfs->ofs = pos;
    return 0;
}

/* 8C0234A8 gdFsGetNumRd: the number of reads the handle has done (0 for no open handle) */
Sint32 gdFsGetNumRd(GDFS gdfs)
{
    if (gdfs == 0 || gdfs->used == 0) {
        return 0;
    }
    return gdfs->trnsed;
}

/* 8C0235EC gdFsGetErrStat: the handle's error (0 for no open handle) */
Sint32 gdFsGetErrStat(GDFS gdfs)
{
    if (gdfs == 0 || gdfs->used == 0) {
        return 0;
    }
    return gdfs->err;
}

/* 8C023736 gdFsReMount: the interface's remount routine, or -1 when the library is not started */
Sint32 gdFsReMount(void)
{
    GdFsIf *p;

    p = DAT_8c0d81a8;
    if (p == 0) {
        return -1;
    }
    return p->remount();
}

/* 8C02374C gdFsFinish: the interface's finish routine, then the interface is forgotten (0) */
void gdFsFinish(void)
{
    GdFsIf *p;

    p = DAT_8c0d81a8;
    if (p != 0) {
        p->finish();
        DAT_8c0d81a8 = 0;
    }
}
