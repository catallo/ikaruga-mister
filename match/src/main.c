/* main.c: the program's start and its frame loop, the sound driver, the JVS board's switches */
#include "sdk.h"
#include <sg_sd.h>
#include "main.h"
#include "sbinit.h"
#include "game.h"
#include "disc.h"

void FUN_8c071a94(void);                    /* Sega's NAOMI library: sets up the Maple bus (the JVS board's) */
void FUN_8c073070(void);                    /* NAOMI library: the credits' set-up */
void FUN_8c0744ac(void);                    /* NAOMI library: finds the JVS boards (nlaJAMMAInit, it seems) */
void FUN_8c073732(void);                    /* NAOMI library: each frame, the JVS boards' answers */
Sint32 FUN_8c0716be(void);                  /* NAOMI library: 1 when the Maple bus is idle */
void FUN_8c073884(void);                    /* NAOMI library: each frame, the next JVS request */
void sy_hw_ff_and_stop(void);                    /* back to the NAOMI's own program (syBtExit, it seems) */
SDE_ERR FUN_8c05ec34(Void *arg1, Sint32 arg2, Sint32 arg3);     /* sdLibInit, it seems */
SDE_ERR FUN_8c05df8c(SDMEMBLK handle);      /* sdDrvInit, it seems */
SDE_ERR FUN_8c05eeac(SDMEMBLK handle);      /* sdMemBlkDestroy, it seems */
SDE_ERR FUN_8c064548(Void);                 /* sdSysFinish, it seems */

/* 8C078374: sets up the system, Ninja and its buffers, the disc and the sound driver, then runs the game a
   frame at a time until it is told to stop, and shuts everything down */
void main(void)
{
    FUN_8c071a94();
    sbInitSystem();
    main_matrix_buf = 0;
    main_vertex_buf = 0;
    main_tex_manage = 0;
    main_tex_sys = 0;
    main_tex_buf = 0;
    main_vb_info.pVertexBuffer = 0;
    njInitDevice();
    njInitSystem(NJD_DSP_AUTO | NJD_RESOLUTION_640x480_NTSCNI, NJD_FRAMEBUFFER_MODE_RGB565, 1);
    main_vb_info.bNoWaitVsync = FALSE;
    main_vb_info.nNumOfMaxPass = 1;
    main_vb_info.sPassInfo[0].bPreSort = FALSE;
    main_vb_info.sPassInfo[0].nSize[0] = -1;
    main_vb_info.sPassInfo[0].nSize[1] = 0x40000;
    main_vb_info.sPassInfo[0].nSize[2] = 0x80000;
    main_vb_info.sPassInfo[0].nSize[3] = 0x40000;
    main_vb_info.sPassInfo[0].nSize[4] = 0x40000;
    main_vb_info.nNumOfTextures = 0x400;
    main_vb_info.nNumOfSmallVQ = 0x80;
    main_vb_info.nTextureMemorySize = 0x80000;
    main_vb_info.nVertexBufferSize = njCalcVertexBufferSize(&main_vb_info);
    main_vb_info.pVertexBuffer = syMalloc(main_vb_info.nVertexBufferSize);
    njInitVertexBufferEx(&main_vb_info);
    if ((main_matrix_buf = syMalloc(32 * sizeof(NJS_MATRIX))) != 0 &&
        (main_vertex_buf = syMalloc(0x1000 * sizeof(NJS_VERTEX_BUF))) != 0 &&
        (main_tex_manage = syMalloc(0x480 * sizeof(NJS_TEXMANAGE))) != 0 &&
        (main_tex_sys = syMalloc(0x480 * sizeof(NJS_TEXSYSTEM))) != 0 &&
        (main_tex_buf = syMalloc(0x80000)) != 0) {
        njInitMatrix(main_matrix_buf, 32);
        njInit3D(main_vertex_buf, 0x1000);
        nuInitTextureBuffer(main_tex_buf, 0x80000);
        njInitTextureEx(main_tex_manage, 0x480, main_tex_sys, 0x480);
        FUN_8c073070();
        FUN_8c0744ac();
        jvs_read();
        if (gdFsMount() == 0) {
            njSetBackColor(0xFF000000, 0xFF000000, 0xFF000000);
            snd_load_driver();
            main_quit = 0;
            main_quit_ok = 1;
            if (game_init() == 0) {
                while (main_quit == 0 || main_quit_ok == 0) {
                    FUN_8c073732();
                    if (FUN_8c0716be() != 0) FUN_8c073884();
                    sw_edges_q();
                    if (mode_frame() != 0) main_quit = 1;
                    njWaitVBlank();
                    if (gdFsIsTrayOpen() == 1) main_quit = 1;
                }
            }
            if (game_exit() != 0) sy_hw_ff_and_stop();
            snd_finish();
        }
    }
    njExitTexture();
    njExitSystem();
    if (main_tex_buf != 0) syFree(main_tex_buf);
    if (main_tex_manage != 0) syFree(main_tex_manage);
    if (main_tex_sys != 0) syFree(main_tex_sys);
    if (main_vertex_buf != 0) syFree(main_vertex_buf);
    if (main_matrix_buf != 0) syFree(main_matrix_buf);
    if (main_vb_info.pVertexBuffer != 0) syFree(main_vb_info.pVertexBuffer);
    sbExitSystem();
    sy_hw_ff_and_stop();
}

/* 8C07867C: starts Sega's sound library and gives the AICA its driver, the disc's MANATEE.DRV */
void snd_load_driver(void)
{
    SDMEMBLK blk = 0;
    Sint32 size = 0;
    void *drv;

    FUN_8c05ec34(0, 0, 0);
    drv = disc_read("MANATEE.DRV", &size);
    sdMemBlkCreate(&blk);
    sdMemBlkSetPrm(blk, drv, size, SDD_MEMBLK_SYNC_FUNC, 0);
    FUN_8c05df8c(blk);
    FUN_8c05eeac(blk);
    syFree(drv);
}

/* 8C0786F0: stops every sound and shuts the sound library down */
void snd_finish(void)
{
    sdSndStopAll();
    sdSndClearFxPrg();
    sdMidiCloseAll();
    sdPstmCloseAll();
    sdShotCloseAll();
    sdMemBlkDestroyAll();
    FUN_8c064548();
}

/* 8C078740: takes the JVS board's last answers out of the NAOMI library's buffers: the system switches and
   each player's switch bytes (the answer to "read switches"), each coin slot's counter (to "read coins") */
void jvs_read(void)
{
    int node, players, bytes, coins, i, j, hi;
    char *p;

    node = nlaJAMMANodes != 0;
    players = nlaJAMMAInfo[node].Switch[NLA_JAMMA_SWITCH_PLAYERS];
    bytes = nlaJAMMAInfo[node].Switch[NLA_JAMMA_SWITCH_BYTES];
    coins = nlaJAMMAInfo[node].Coin;
    p = nlaJAMMAInput[node] + (int)nlaJAMMAAcknowledgeIndex[node][NLA_JAMMA_COMMAND_SWITCH_READ];
    if (*p == NLA_JAMMA_REPORT_OK) {
        p++;
        jvs_system = *p++;
        for (i = 0; i < players; i++)
            for (j = 0; j < bytes; j++)
                jvs_switches_q[i][j] = *p++;
    }
    if (coins >= 1) {
        p = nlaJAMMAInput[node] + (int)nlaJAMMAAcknowledgeIndex[node][NLA_JAMMA_COMMAND_COIN_READ];
        if (*p == NLA_JAMMA_REPORT_OK) {
            p++;
            for (i = 0; i < coins; i++) {
                hi = *p++;
                jvs_coins[i] = (hi << 8) + *p++;
            }
        }
    }
}

/* 8C0788F4: a player's switch bytes to the game's button bits, with what is held, what is not, what went down
   and what went up this frame. Returns the player's service switch */
Uint8 pad_read(Uint8 player)
{
    Uint16 sw;
    Uint32 bits;
    Pad *pad;

    sw = jvs_switches_q[player][1] << 8 | jvs_switches_q[player][0];
    bits = 0;
    if (sw & 1 << _NLAJ_SW_IN_START) bits |= PAD_START;
    if (sw & 1 << _NLAJ_SW_IN_PUSH1) bits |= PAD_B1;
    if (sw & 1 << _NLAJ_SW_IN_PUSH2) bits |= PAD_B2;
    if (sw & 0x100 << _NLAJ_SW_IN_PUSH3) bits |= PAD_B3;
    if (sw & 1 << _NLAJ_SW_IN_UP) bits |= PAD_UP;
    if (sw & 1 << _NLAJ_SW_IN_DOWN) bits |= PAD_DOWN;
    if (sw & 1 << _NLAJ_SW_IN_LEFT) bits |= PAD_LEFT;
    if (sw & 1 << _NLAJ_SW_IN_RIGHT) bits |= PAD_RIGHT;
    pad = pad1_q[player];
    pad->pressed = pad->off;
    pad->released = pad->on;
    pad->on = bits;
    pad->pressed &= bits;
    pad->off = ~bits;
    pad->released &= ~bits;
    return sw & 1 << _NLAJ_SW_IN_SERVICE;
}

/* 8C0789C0: each frame, reads the JVS board and both players' buttons, then the test and service switches */
void sw_edges_q(void)
{
    Uint8 service1, service2;
    Sint32 on, off;

    jvs_read();
    service1 = pad_read(0);
    service2 = pad_read(1);
    on = (nlaInput6149[_NLA_NAOMI_IO_PORTF] & 1 << _NLA_NAOMI_IO_PORTF_PUSHSW1) == 0 |
         (jvs_system & 1 << _NLAJ_SYSTEM_IN_TEST) != 0;
    off = on ^ 1;
    sw_test.pressed = sw_test.off;
    sw_test.pressed &= on;
    sw_test.released = sw_test.on;
    sw_test.released &= off;
    sw_test.on = on;
    sw_test.off = off;
    on = (nlaInput6149[_NLA_NAOMI_IO_PORTF] & 1 << _NLA_NAOMI_IO_PORTF_PUSHSW2) == 0 | service1 != 0 | service2 != 0;
    off = on ^ 1;
    sw_service.pressed = sw_service.off;
    sw_service.pressed &= on;
    sw_service.released = sw_service.on;
    sw_service.released &= off;
    sw_service.on = on;
    sw_service.off = off;
}
