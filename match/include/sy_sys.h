/* sy_sys.h: the system library's fiber, callback, file-system and interrupt-mask routines of Sega's Shinobi
   (match/src/sy_sys.c, tests in match/tests/sy_sys.py), and the hardware routines the start-up calls. */
#ifndef SY_SYS_H
#define SY_SYS_H

#include "sdk.h"

/* 8C029C96 (syFbrInitEx, sg_syfbr.h): the fiber system for the main thread: the fibers' table, the interrupt stack,
   the thread as a fiber; the SDK's prototypes of syFbrInit, syFbrSetIntStack, syFbrConvertThreadToFiber and syFbrExit
   come with sdk.h */
/* 8C02A526: waits for the vertical blank, then sets the border colour (Kamui) */
void syWaitVBlankBorder(Sint32 colour);
/* 8C02B664: sets the hardware register at 0xA05F811C to 0xFF, then calls two of the system's routines */
void sy_hw_ff_and_stop(void);
/* 8C02C00C: the callback system's start: it saves the interrupt mask, raises it and restores it */
void syCallbackInit(void);
/* 8C02C092: the callback system's end: each of its 256 handlers in use with priority above -0xE0 is removed */
void syCallbackFinish(void);
/* 8C02C7B0: the file system's start: the file system, then its default device (the disc's interface) */
void syFsInit(void);
/* 8C02C7CA: the file system's end */
void syFsFinish(void);
/* 8C065D48: the file system's mount check for a unit: returns vmsfs_ismount's result */
Sint32 buIsReady(Sint32 unit);

/* the routines these call that are not in the SDK's headers (declared here) */
void kmyWaitVBlank(Sint32 a);                                        /* 8C03BA20 */

/* the callback table: 256 entries of 16 bytes at 8C119E14; byte 12 the priority, byte 13 1 when in use */
extern Uint8 sy_cb_table[0x100][0x10];
/* the file system's default device (the disc's), at 8C0D6D00 */
extern Uint8 sy_fs_dev[];
/* 8C0335A0: a wrapper that takes its colour from the stack (its first word after the caller's push), not from r4:
   the caller pushes it in the delay slot of the jsr. C passes it as the fifth argument. */
void kmSetBorderColor(Sint32 r4, Sint32 r5, Sint32 r6, Sint32 r7, Sint32 colour);
Sint32 FUN_8c02c504(Sint32 id);                                      /* the callback handler removal, 444 bytes */
void FUN_8c073668(void);
void FUN_8c071252(void);
Sint32 cvFsInit(void);                                               /* 8C028476 */
Sint32 cvFsFinish(void);                                             /* 8C0284C6 */
Sint32 cvFsAddDev(void *dev, void *iface, Sint32 mode);              /* 8C02853A */
Sint32 cvFsSetDefDev(void *dev);                                     /* 8C028726 */
void gdCiGetInterface(void);                                         /* 8C021474 (its address is given, not called) */
Sint32 vmsfs_ismount(Sint32 unit);                                   /* 8C068CE8 */

#endif
