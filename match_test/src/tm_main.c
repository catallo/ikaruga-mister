/* tm_main.c: the test program's start and end (tm_main.h): the libraries' start in order, the static initialisers
   and their teardown, the interrupt mask, and the sound driver's start. */
#include "sdk.h"
#include "tm_main.h"

/* the test program's own data and routines outside this file (names_test.tsv) */
extern Uint32 DAT_8c04fae0;             /* 8C04FAE0: the first free address after the program (the heap starts there, aligned) */
extern Uint8 DAT_8c090f94[];            /* 8C090F94: the interrupt stack; its end (+0x5000, 8C095F94) is the stack syHwInit is given */
extern Uint8 DAT_8c090f14[];            /* 8C090F14: the first argument of syFbrInitEx */
extern Uint8 DAT_8c0a2358[];            /* 8C0A2358: the peripherals' work (pdInitPeripheral, aligned to 32 bytes) */
extern Uint8 DAT_8c0ae378[];            /* 8C0AE378: the peripherals' buffer (pdInitPeripheral, aligned to 32 bytes) */
extern Uint8 DAT_8c0a0fc4[];            /* 8C0A0FC4: the file system's buffer (gdFsInit2Ovl, aligned to 32 bytes) */
extern Uint8 DAT_8c0555b8[];            /* 8C0555B8: the sound driver's image, copied from here (0x23D8 bytes) */
extern Sint32 DAT_8c052760[];           /* 8C052760: the static initialisers' table (start and end are this one address) */

extern void syWaitVBlankBorder(Sint32 colour);
extern void pdInitPeripheral(Sint32 mode, void *work, void *buf);
extern void pdExitPeripheral(void);
extern void syCallbackInit(void);
extern void syCallbackFinish(void);
extern void FUN_8c0221b6(Sint32 n, void *buf, Sint32 size, void *buf2);   /* the file system's start (gdFsInit2Ovl's thunk) */
extern void FUN_8c041dd8(Sint32 a, Sint32 b, Sint32 c);
extern void sb_static_initializers(void);
extern void sb_destroy_global_chain(void);
extern Sint32 sdMemBlkCreate(void **handle);
extern Sint32 sdMemBlkSetPrm(void *handle, void *ptr, Uint32 sz, void *cb, void *arg);
extern Sint32 sdDrvInit(void *handle);
extern Sint32 sdMemBlkDestroy(void *handle);
extern Sint32 sdMemBlkSetTransferMode(Sint32 mode);

/* 8C04D624 tm_irq_mask: the SH-4's interrupt mask (SR bits 4 to 7, IMASK) is set to the low 4 bits of the argument,
   the other bits of SR kept; returns that value shifted into place */
int tm_irq_mask(unsigned int level)
{
#ifdef __MWERKS__
    register Uint32 sr = 0;

    asm {
        STC SR, sr
    };
    sr = (sr & 0xFFFFFF0F) | ((level & 0x0F) << 4);
    asm {
        LDC sr, SR
    };
#endif
    return (level & 0x0F) << 4;
}

/* 8C04D528 tm_init: the test program's start, as the boot runs it: the interrupt mask set to 15, the VBlank wait,
   the hardware on the interrupt stack, the heap from the program's end up to 0x8D000000 (aligned to 32 bytes), the
   static initialisers, the frame buffer, the peripherals and the callbacks, the file system on its buffers, and the
   file system's own start */
void tm_init(void)
{
    Uint32 heap;

    tm_irq_mask(15);
    syWaitVBlankBorder(0);
    syHwInit(DAT_8c090f94 + 0x5000);
    heap = ((DAT_8c04fae0 | 0x80000000u) + 31) & 0xFFFFFFE0u;
    syMallocInit((void *)heap, 0x8D000000u - heap);
    tm_static_init();
    syFbrInitEx(DAT_8c090f14, 16, DAT_8c090f94 + 0x5000, 0);
    pdInitPeripheral(0,
                     (void *)((((Uint32)DAT_8c0ae378) + 31) & 0xFFFFFFE0u),
                     (void *)((((Uint32)DAT_8c0a2358) + 31) & 0xFFFFFFE0u));
    syCallbackInit();
    tm_irq_mask(0);
    FUN_8c0221b6(8, (void *)((((Uint32)DAT_8c0a0fc4) + 31) & 0xFFFFFFE0u), 0x400,
                 (void *)((((Uint32)(DAT_8c090f94 + 0x5000)) + 31) & 0xFFFFFFE0u));
    syFsInit();
}

/* 8C04D644 tm_exit: the test program's end: the libraries closed in turn, the static teardown, and the interrupt
   mask set to 15 last */
void tm_exit(void)
{
    syFsFinish();
    gdFsFinish();
    syCallbackFinish();
    pdExitPeripheral();
    syFbrExit();
    tm_static_fini();
    syMallocFinish();
    syHwFinish();
    tm_irq_mask(15);
}

/* 8C04D6A8 tm_static_init: CodeWarrior's static initialisers: each non-zero, non-(-1) routine of the table is called
   in turn, from its start to its end, then sb_static_initializers runs. The table is empty in this program (its start
   and its end are the one address), so the loop's body never runs */
void tm_static_init(void)
{
    Sint32 *p;
    Sint32 *end;

    for (p = DAT_8c052760, end = DAT_8c052760; p < end; p++) {
        if (*p != 0 && *p != -1)
            ((void (*)(void))*p)();
    }
    sb_static_initializers();
}

/* 8C04D6EC tm_static_fini: the same walk over the table for the global destructors' routines (also empty here), then
   sb_destroy_global_chain runs the registered destructors */
void tm_static_fini(void)
{
    Sint32 *p;
    Sint32 *end;

    for (p = DAT_8c052760, end = DAT_8c052760; p < end; p++) {
        if (*p != 0 && *p != -1)
            ((void (*)(void))*p)();
    }
    sb_destroy_global_chain();
}

/* 8C04DB18 tm_snd_init: the sound driver's start: its image (0x23D8 bytes) is copied to a 0x8F80-byte heap buffer,
   a memory block is created on the buffer, the driver is started with it, the block is destroyed, the transfers go
   by DMA (mode 1), and the buffer is freed */
void tm_snd_init(void)
{
    void *buf;
    void *handle;

    buf = syMalloc(0x8F80);
    syMemCopy4(buf, DAT_8c0555b8, 0x23D8);
    FUN_8c041dd8(0, 0, 0);
    handle = 0;
    sdMemBlkCreate(&handle);
    sdMemBlkSetPrm(handle, buf, 0, (void *)-1, 0);
    sdDrvInit(handle);
    sdMemBlkDestroy(handle);
    sdMemBlkSetTransferMode(1);
    syFree(buf);
}
