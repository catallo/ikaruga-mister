/* gd_ci.h: the GD-ROM library's CI layer (Sega's gdci.obj: gdCi*, the routines the game calls for files) and the
   file system's handle table it keeps (match/src/gd_ci.c). The file system itself is Sega's gdFs* (sg_gd.h). */
#ifndef GD_CI_H
#define GD_CI_H

#include "sdk.h"

/* one entry of the table of open files: eight of them at DAT_8c117208, 12 bytes each */
typedef struct GdCiEntry {
    Sint32 used;            /* +0: 1 when the entry is open (FUN_8c021902 takes an entry whose first word is 0) */
    GDFS hn;                /* +4: the file system's handle (gdFsOpen) */
    Sint32 state;           /* +8: 0 nothing read, 1 stat says read ended, 2 a read was asked for, 3 stat says busy */
} GdCiEntry;

/* one file of a directory, as gdCiLoadDirInfo writes it: 48 bytes each */
typedef struct GdCiFileInfo {
    Uint8 unk_00[9];        /* +0: not written by gdCiLoadDirInfo */
    Sint8 name[33];         /* +9: the file name, zero filled after its characters */
    Uint8 unk_2A[2];        /* +0x2A: not written */
    Sint32 size;            /* +0x2C: the file's size (the directory record's) */
} GdCiFileInfo;

/* the error function gdCiEntryErrFunc sets (DAT_8c0d80c0), with the object it is given (DAT_8c0d80c4) */
typedef void (*GdCiErrFunc)(void *obj, const char *msg, Sint32 code);
extern GdCiErrFunc DAT_8c0d80c0;
extern void *DAT_8c0d80c4;

/* the library's routines the CI layer calls, with the addresses they have in the game (for the names of the
   routines Ghidra did not name: FUN_ and DAT_ names resolve to their address, match/GUIDE.md) */
void FUN_8c021984(const char *routine, const void *msg, Sint32 code);   /* builds the error message in DAT_8c117268 */
void FUN_8c02192e(void *entry);                                         /* calls DAT_8c0d80c0 with the message */
GdCiEntry *FUN_8c021902(void);                                          /* the first free entry of the table, or 0 */
void FUN_8c021924(GdCiEntry *entry);                                    /* frees an entry (its three words to 0) */
void *gdCiGetGdfsWork(void);                                            /* 8C02147A: the file system's work area */

/* the routines' names, as the messages carry them (the game's strings: the names are never made here) */
extern char DAT_8c0d5afc[], DAT_8c0d5b10[], DAT_8c0d5b24[], DAT_8c0d5b30[], DAT_8c0d5b3c[], DAT_8c0d5b48[];
extern char DAT_8c0d5b58[], DAT_8c0d5b6c[];

/* the message blocks the routines name (the game's data: a code and the text at +4, see FUN_8c021984) */
extern Uint8 DAT_8c0d8134[], DAT_8c0d8144[], DAT_8c0d814c[], DAT_8c0d8154[], DAT_8c0d815c[], DAT_8c0d8164[];
extern Uint8 DAT_8c0d816c[], DAT_8c0d817c[], DAT_8c0d8174[], DAT_8c0d8184[];

/* the table of entries (DAT_8c117208, eight of them) and the error message the library builds (DAT_8c117268) */
extern Uint8 DAT_8c117208[], DAT_8c117268[];

/* the routines of this file (match/src/gd_ci.c), in address order */
void gdCiExecServer(void);                                              /* 8C02149A */
void gdCiEntryErrFunc(GdCiErrFunc errfunc, void *obj);                  /* 8C0214B4 */
Sint32 gdCiGetFileSizeEx(const char *name, GDFS_DIRREC dirrec);         /* 8C0214C8 */
Sint32 gdCiGetFileSize(const char *name);                               /* 8C021518 */
GdCiEntry *gdCiOpen(const char *name, GDFS_DIRREC dirrec, Sint32 flag); /* 8C021576 */
void gdCiClose(GdCiEntry *e);                                           /* 8C021602 */
Sint32 gdCiSeek(GdCiEntry *e, Sint32 sctno, Sint32 type);              /* 8C021620 */
Sint32 gdCiTell(GdCiEntry *e);                                          /* 8C021652 */
Sint32 gdCiReqRd(GdCiEntry *e, Sint32 nsct, void *buf);                 /* 8C0216AC */
void gdCiStopTr(GdCiEntry *e);                                          /* 8C0216E4 */
Sint32 gdCiGetStat(GdCiEntry *e);                                       /* 8C0216FA */
Sint32 gdCiGetSctLen(void);                                             /* 8C02172E */
Sint32 gdCiGetNumTr(GdCiEntry *e);                                      /* 8C021734 */
Sint32 gdCiChangeDir(const char *name);                                 /* 8C021740 */
Sint32 gdCiGetNumFiles(void);                                           /* 8C021774 */
Sint32 gdCiIsExistFile(const char *name);                               /* 8C0217D8 */
Sint32 gdCiLoadDirInfo(GdCiFileInfo *out, Sint32 max);                  /* 8C021836 */
Sint32 gdCiGetMaxByteRate(void);                                        /* 8C0218FC */

#endif
