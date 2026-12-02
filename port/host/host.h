#ifndef HOST_H
#define HOST_H
extern int ika_frame_count, ika_frame_limit;
int ika_regs_map(void);        /* kamui.c: the registers' page at 0xA05F0000 (palette RAM, SB_SBREV) */
void ika_input_event(const void *sdl_event);   /* jvs.c: an SDL event (controllers coming and going) */
int ika_aica_map(void);        /* snd_host.c: the AICA's RAM at 0xA0800000, the chip */
void ika_snd_frame(void);      /* a frame's samples, at each vertical blank */
void ika_snd_close(void);
int ika_backup_map(void);       /* backup.c: the backup SRAM at 0xA0200000, from backup.bin */
void ika_backup_sync(void);     /* written to backup.bin if it changed */
int ika_snd_selftest(void);    /* IKA_SNDTEST=1 */
void ika_aica_pump(int cycles);     /* the ARM7 run for that many of its cycles (22.5792 MHz) */
void ika_aica_pump_us(int us);
void ika_jvs_frame(void);        /* jvs.c: the board's inputs, once a frame */
int ika_board_map(void);       /* bios.c: the board's ROM area at 0xA01FFD00 */
void ika_bios_init(void);      /* bios.c: the BIOS's settings at their addresses (after the image is loaded) */
#endif
