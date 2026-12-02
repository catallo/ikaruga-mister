/* gd_fs.h: the GD-ROM file system's interface table (Sega's gdfsif_): the library's device functions, reached through
   DAT_8c0d81a8 (match/src/gd_fs.c). The handle and work types are Sega's (sg_gd.h, GDFS_HANDLE). */
#ifndef GD_FS_H
#define GD_FS_H

#include "sdk.h"

typedef struct GdFsIf {
    Uint32 unk_00[5];                   /* +0x00 to +0x13: not used by these routines */
    Sint32 (*remount)(void);            /* +0x14: gdFsReMount's routine */
    void (*finish)(void);               /* +0x18: gdFsFinish's routine */
} GdFsIf;

extern GdFsIf *DAT_8c0d81a8;            /* 8C0D81A8: the interface table, 0 when the library is not started */

#endif
