/* sbinit.c: the system's set-up and shut-down. It is Sega's sbinit.c (the SDK's sample, "you can change a
   description of this place according to a system") as a NAOMI program has it: the heap runs to the end of the
   NAOMI's 32 MB, and there are fibers, callbacks and the file system for middleware besides. */
#include "sdk.h"
#include "sbinit.h"

#define P1AREA      0x80000000
#define WORK_END    0x8E000000      /* the end of the NAOMI's RAM */

extern Uint8 *DAT_8c0d5774;         /* _BSG_END: the end of the program's own data (the linker's) */
#define _BSG_END DAT_8c0d5774

#define HEAP_AREA   ((void *)((((Uint32)_BSG_END | P1AREA) + 31) & 0xFFFFFFE0))
#define HEAP_SIZE   (WORK_END - (Uint32)HEAP_AREA)

typedef void (*SB_FUNC)(void);
extern SB_FUNC sb_ctors[], sb_ctors_end[];      /* both tables are empty in this program: each end is its start */
extern SB_FUNC sb_dtors[], sb_dtors_end[];

extern void set_imask(int level);     /* the SDK: the interrupt mask (Sh4_mwerks.h) */
void FUN_8c02a526(Sint32 a);        /* waits for the vertical blank, then sets the border's colour (Kamui) */
void FUN_8c029e8e(void);            /* syRtcFinish, it seems */
void sb_static_initializers(void);            /* CodeWarrior's __call_static_initializers (an empty routine here) */
void sb_destroy_global_chain(void);
void FUN_8c0221b6(Sint32 max_open, void *gdfs_work, Sint32 max_dirent, void *dirbuf);   /* gdFsInit2, it seems: a jump to gdFsInit2Ovl */

/* 8C078A8C */
void sbInitSystem(void)
{
    set_imask(15);
    FUN_8c02a526(0);
    syHwInit(sb_int_stack + sizeof(sb_int_stack));
    syMallocInit(HEAP_AREA, HEAP_SIZE);
    sb_constructors();
    syFbrInitEx(sb_fbr_work, 16, sb_int_stack + sizeof(sb_int_stack), 0);
    pdInitPeripheral(PDD_PLOGIC_ACTIVE, (void *)(((Uint32)gMapleRecvBuf + 31) & 0xFFFFFFE0),
                     (void *)(((Uint32)gMapleSendBuf + 31) & 0xFFFFFFE0));
    syCallbackInit();
    set_imask(0);
    FUN_8c0221b6(SB_FILES, (void *)(((Uint32)gdfswork + 31) & 0xFFFFFFE0), SB_BUFFERS,
                 (void *)(((Uint32)gdfscurdir + 31) & 0xFFFFFFE0));
    syFsInit();
    syRtcInit();
}

/* 8C078BA0 */
void sbExitSystem(void)
{
    FUN_8c029e8e();
    syFsFinish();
    gdFsFinish();
    syCallbackFinish();
    pdExitPeripheral();
    syFbrExit();
    sb_destructors();
    syMallocFinish();
    syHwFinish();
    set_imask(15);
}

/* 8C078C20: the routines to call before main's work: a table of them, then the compiler's own */
void sb_constructors(void)
{
    SB_FUNC *p;

    for (p = sb_ctors; p < sb_ctors_end; p++)
        if (*p != 0 && *p != (SB_FUNC)-1) (*p)();
    sb_static_initializers();
}

/* 8C078C60: and those to call at the end */
void sb_destructors(void)
{
    SB_FUNC *p;

    for (p = sb_dtors; p < sb_dtors_end; p++)
        if (*p != 0 && *p != (SB_FUNC)-1) (*p)();
    sb_destroy_global_chain();
}
