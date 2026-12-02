/* tm_loop.c: the test program's main routine (tm_loop.h): the libraries started in turn, the test menu started, the
   frame loop, and the end. */
#include "sdk.h"
#include "sy_sys.h"
#include "tm_loop.h"
#include "tm_main.h"
#include "tm_snd.h"
#include "tm_pages_a.h"
#include "tm_pages_b.h"

/* the routines of this program and the libraries that the headers above do not declare (names_test.tsv, match_test/names) */
extern void FUN_8c047388(void);         /* 8C047388: the SH-4's start (no arguments, its result not used) */
extern void FUN_8c048964(void);         /* 8C048964: the start of the hardware's tables, then FUN_8c048854 */
extern void FUN_8c049da0(void);         /* 8C049DA0: clears the tables of the screen's buffers */
extern void FUN_8c02e984(void);         /* 8C02E984: the system manager's end (the fibers and the interrupt chains) */
extern void pdKbdInit(void);
extern void pdKbdExit(void);
extern void syMngInit(void);
extern void nlaVblankFunction(void);            /* 8C073732: each frame, the coins, the credit service and the meters */

/* 8C04D730 tm_loop: the test program's main routine. The start: the SH-4's start, the device, the system with its
   vertex buffer (sized by the library, from syMalloc), the matrix, the 3D and the texture buffers (each from syMalloc:
   a failed one ends the program at once), the texture manager, the start-up routines, the file system's mount (a
   failure ends the program at once), the mouse, the keyboard, the manager and the sound driver, the port 0's
   peripheral, and the test menu's start. If the menu starts, the frame loop runs until a quit flag is set: the page
   routine's nonzero return, the pad 0's reset, or the tray open. Then the test menu's call, the sound's end and the
   keyboard and mouse closed. The end: the textures and the system closed, the buffers freed (those that were
   allocated), tm_exit, and the hardware stopped. Returns nothing. */
void tm_loop(void)
{
    FUN_8c047388();
    tm_init();
    tm_matrixbuf = 0;
    tm_vertexbuf = 0;
    tm_texmng = 0;
    tm_texsys = 0;
    tm_texbuf = 0;
    tm_vbinfo.pVertexBuffer = 0;
    njInitDevice();
    njInitSystem(0x80000038, 0, 1);
    tm_vbinfo.bNoWaitVsync = 0;
    tm_vbinfo.nNumOfMaxPass = 1;
    tm_vbinfo.sPassInfo[0].bPreSort = 0;
    tm_vbinfo.sPassInfo[0].nSize[0] = -1;
    tm_vbinfo.sPassInfo[0].nSize[1] = 0x40000;
    tm_vbinfo.sPassInfo[0].nSize[2] = 0x80000;
    tm_vbinfo.sPassInfo[0].nSize[3] = 0x40000;
    tm_vbinfo.sPassInfo[0].nSize[4] = 0x40000;
    tm_vbinfo.nTextureMemorySize = 0xE0000;
    tm_vbinfo.nNumOfTextures = 0x80;
    tm_vbinfo.nNumOfSmallVQ = 0x80;
    tm_vbinfo.nVertexBufferSize = njCalcVertexBufferSize(&tm_vbinfo);
    tm_vbinfo.pVertexBuffer = syMalloc(tm_vbinfo.nVertexBufferSize);
    njInitVertexBufferEx(&tm_vbinfo);

    tm_matrixbuf = syMalloc(0x800);
    if (tm_matrixbuf == 0)
        goto done;
    tm_vertexbuf = syMalloc(0x40000);
    if (tm_vertexbuf == 0)
        goto done;
    tm_texmng = syMalloc(0x1800);
    if (tm_texmng == 0)
        goto done;
    tm_texsys = syMalloc(0x2800);
    if (tm_texsys == 0)
        goto done;
    tm_texbuf = syMalloc(0x80000);
    if (tm_texbuf == 0)
        goto done;

    njInitMatrix(tm_matrixbuf, 32);
    njInit3D(tm_vertexbuf, 0x1000);
    nuInitTextureBuffer(tm_texbuf, 0x80000);
    njInitTextureEx(tm_texmng, 0x100, tm_texsys, 0x100);
    FUN_8c048964();
    FUN_8c049da0();
    tm_page_load();
    if (gdFsMount() != 0)
        goto done;
    pdMouseInit();
    pdKbdInit();
    syMngInit();
    tm_snd_init();
    tm_peripheral = pdGetPeripheral(0);
    tm_quit = 0;
    tm_ready = 1;

    if (tm_menu_init() == 0) {
        while (tm_quit == 0 || tm_ready == 0) {
            nlaVblankFunction();
            tm_input_update();
            njStartDraw();
            if (tm_page_call() != 0)
                tm_quit = 1;
            njRender();
            njWaitVBlank();
            if (pdIsPadReset(0) == 1)
                tm_quit = 1;
            if (gdFsIsTrayOpen() == 1)
                tm_quit = 1;
        }
    }
    if (tm_call_then_zero() != 0)
        sy_hw_ff_and_stop();
    tm_snd_finish();
    FUN_8c02e984();
    pdKbdExit();
    pdMouseExit();

done:
    njExitTexture();
    njExitSystem();
    if (tm_texbuf != 0)
        syFree(tm_texbuf);
    if (tm_texmng != 0)
        syFree(tm_texmng);
    if (tm_texsys != 0)
        syFree(tm_texsys);
    if (tm_vertexbuf != 0)
        syFree(tm_vertexbuf);
    if (tm_matrixbuf != 0)
        syFree(tm_matrixbuf);
    if (tm_vbinfo.pVertexBuffer != 0)
        syFree(tm_vbinfo.pVertexBuffer);
    tm_exit();
    sy_hw_ff_and_stop();
}
