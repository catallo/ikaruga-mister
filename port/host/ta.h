#ifndef IKA_TA_H
#define IKA_TA_H
#include <stdint.h>
/* the PowerVR's texture memory (8 MB), as Kamui's texture routines see it: offsets from 0 (the SH-4's 0xA4000000) */
#define IKA_VRAM_SIZE 0x800000u
extern uint8_t ika_vram[IKA_VRAM_SIZE];
void ika_vram_write(uint32_t addr, const void *src, uint32_t n);   /* addr: an offset, or 0x04/0x05/0xA4.. mapped */
void *ika_vram_ptr(uint32_t addr);
/* the palette RAM: entry i from a word in the format kmSetPaletteBank's mode names (0 ARGB1555, 1 RGB565, 2 ARGB4444,
   3 ARGB8888) */
void ika_pal_write(unsigned i, uint32_t raw, int mode);
/* the TA */
void ika_ta_feed(const uint32_t w[8]);     /* one 32-byte chunk of the parameter stream */
void ika_ta_frame(void);                   /* the frame's start: the lists emptied, the strip state reset */
void ika_ta_selftest(void);                /* a textured quad and a gouraud strip, through the decoder */
extern unsigned ika_ta_stat_chunks, ika_ta_stat_strips, ika_ta_stat_sprites, ika_ta_stat_frame_strips,
    ika_ta_stat_last_render_strips;
/* (the port's own library's way in, ika_ta_own_state and ika_ta_own_strip, is declared in own/own_out.h) */
/* host/video.c */
void ika_video_begin(void);                /* idempotent: the first frame's lists opened */
void ika_video_render(void);               /* kmRender: draw the frame's lists into the frame buffer, begin the next */
void ika_video_frame(int index);           /* njWaitVBlank: show the last render, save it with IKA_SHOT, pace */
void ika_video_background(const float xyz[3][3], const uint32_t argb[3]);   /* kmSetBackGroundPlane */
extern unsigned ika_video_renders;
#endif
