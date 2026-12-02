/*
 * mister_front.h  The native Ikaruga's MiSTer front end (IKA_MISTER): the picture on the Pinedra GPU core
 * (mister_pinedra.c, rd_gl1), the sound to /dev/MrAudio (mister_audio.c), the controls (mister_input.c), and the
 * start-up and quit (mister_front.c). Adapted from CvS2's ports/port/mister (MISTER.md there; see NOTICE.md here).
 */
#ifndef MISTER_FRONT_H
#define MISTER_FRONT_H

#include <stdint.h>

/* start-up, after the RAM and the image are in place and before the game's main; 0 on failure */
int mister_init(void);
void mister_exit(void);
uint64_t mister_us(void);
int mister_async_fd(int fd);                /* a pipe's end whose writes a thread copies to fd (the SD card is sync) */
void mister_log_direct(void);               /* stderr straight to its file again, the pipe's rest written first */                   /* CLOCK_MONOTONIC, in microseconds */
int mister_quit_requested(void);            /* Start and Coin held two seconds (the controls) */
int mister_quit_pending(void);              /* that, or SIGTERM/SIGINT (the launcher's restart): the frame's end */

/* the picture: the frame's lists drawn by the core's OpenGL, then shown at the core's vblank */
int mister_gl_init(void);                   /* 0 without the core's libGL or a context */
void mister_gl_draw(void);                  /* the lists of rd_frame drawn (rd_gl1_end_frame) */
void mister_res_poll(void);                 /* a test's change of the picture's size, between two frames (IKA_RES_AT) */
unsigned mister_options(int* width, int* lines, int* soft, int* chain, int* rotate);   /* the OSD's options (mister_input.c); 0: none */
void mister_gl_swap(void);                  /* shown from the next vblank, waited for when vsynced */
int mister_gl_vsynced(void);
void mister_gl_read(uint32_t* argb);        /* the last frame drawn, for IKA_SHOT */
void mister_gl_exit(void);

/* the sound: the AICA's samples (44.1 kHz, ika_snd_frame) resampled to MrAudio's 48 kHz, stretched a little to keep
   about three frames queued by the FPGA's own count */
int mister_audio_open(void);                /* 0 when /dev/MrAudio can't be opened */
int mister_audio_on(void);                  /* 1 while the sound goes to /dev/MrAudio: the game then runs in real time */
void mister_audio_put(const int16_t* s, int n);  /* a frame's samples, 44.1 kHz stereo */
void mister_audio_close(void);

/* the controls: the keyboard's and pads' bits in the JVS switch bytes, as jvs.c's SDL reader fills them */
void mister_read_devices(unsigned out[2][2], unsigned* sys, unsigned coin_down[2]);

#endif
