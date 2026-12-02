/* sd_g_module.c: the sound library's module tables, set up when the library starts (Sega's sg_sd2: sdModuleRefInit): the
   state's pointers to the work blocks (sd_handles, 0x70 bytes a port) and the stream records (sd_port_recs), the slot
   table (+0x3A, sixteen bytes) set to 0xFF, and the work blocks of the MIDI (8), one-shot (64) and PCM stream (16) ports
   marked with their type and number. */
#include "sd_g_pstm.h"

extern void *memset();          /* the game's memset (8C0...), run as it is */

/* 8C0616F0: the module tables are cleared and marked; the state's counts are 0. Always 0 */
Sint32 sdModuleRefInit(void)
{
    Sint32 i;
    Uint32 k;
    SdPstmPort *p;

    memset(sd_handles, 0xFF, 0x2760);
    memset(sd_port_recs, 0xFF, 0x2A00);
    SD_G_PTR(0) = sd_handles;
    SD_G_PTR(4) = sd_port_recs;
    SD_G_U8(0x37) = 0;
    SD_G_U8(0x38) = 0;
    SD_G_U8(0x39) = 0;
    for (i = 0; i < 16; i++) SD_G_U8(0x3A + i) = 0xFF;
    for (k = 0; k < 0x26F0; k += 0x70) {
        SD_G_PTR(0)[k + 1] = 0;
        *(Uint32 *)(SD_G_PTR(0) + k + 0x6C) = 0;
    }
    for (i = 0; i < 8; i++) {                       /* the MIDI ports: 'MIDI' and the number */
        *(Uint32 *)(SD_G_PTR(0) + 0x70 * i + 0x144) = 0x4944494D;
        SD_G_PTR(0)[0x70 * i + 0xE0] = (Uint8)i;
    }
    for (i = 0; i < 0x40; i++) {                    /* the one-shot ports: 'SHOT' and the number */
        *(Uint32 *)(SD_G_PTR(0) + 0x70 * i + 0x4C4) = 0x544F4853;
        SD_G_PTR(0)[0x70 * i + 0x460] = (Uint8)i;
    }
    for (i = 0; i < 16; i++) {                      /* the stream ports: 'PSTM' and the number, in the work and the record */
        p = &((SdPstmPort *)SD_G_PTR(4))[i];
        *(Uint32 *)(SD_G_PTR(0) + 0x70 * i + 0x20C4) = 0x4D545350;
        SD_G_PTR(0)[0x70 * i + 0x2060] = (Uint8)i;
        p->magic = 0x4D545350;
        p->index = i;
        p->play_req = 0;
        p->onmem = 0;
        p->chunk = 0;
        p->flag26c = 0;
    }
    *(Uint32 *)(SD_G_PTR(0) + 0x64) = 0x4C424C47;   /* 'GLBL' */
    SD_G_PTR(0)[0] = 0;
    *(Uint32 *)(SD_G_PTR(0) + 0xD4) = 0x41444447;   /* 'GDDA' */
    SD_G_PTR(0)[0x70] = 0;
    return 0;
}
