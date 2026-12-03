// Pads shared from MiSTer_IKARUGA to the game. joy_mask bits are the game's
// buttons (on Pinedra's core the wrapper maps its buttons to them): 0 right,
// 1 left, 2 down, 3 up, 4 LP, 5 MP, 6 HP, 7 LK, 8 MK, 9 HK, 10 Start, 11 Coin,
// 12 Test, 13 Service. The game's first start unpacking its
// data is shown on the OSD from unpack_*: a game sees them when the page is
// that long. Version 2 adds the OSD's opens (the game's saves are written then),
// version 3 the OSD's options for the game.
#ifndef IKA_JOY_SHM_H
#define IKA_JOY_SHM_H

#include <stdint.h>

#define IKA_JOY_SHM_PATH    "/dev/shm/ikaruga-joy"
#define IKA_JOY_SHM_MAGIC   0x52414B49u   /* "IKAR" */
#define IKA_JOY_SHM_VERSION 3   // 2: osd_opens, osd_visible; 3: opt_* (the game reads 1 and 2 too)
#define IKA_JOY_PLAYERS     2

typedef struct {
	uint32_t magic;
	uint32_t version;
	uint32_t joy_mask[IKA_JOY_PLAYERS];
	int8_t   left_stick_x[IKA_JOY_PLAYERS];
	int8_t   left_stick_y[IKA_JOY_PLAYERS];
	int8_t   right_stick_x[IKA_JOY_PLAYERS];
	int8_t   right_stick_y[IKA_JOY_PLAYERS];
	uint32_t unpack_kb, unpack_kb_total;   // none while the total is 0
	char     unpack_name[32];
	// version 2: the OSD opened this many times, and whether it shows now; the game writes its saves (backup.bin)
	// when the count moves, as an FPGA core writes its NVRAM when the OSD opens
	uint32_t osd_opens;
	uint32_t osd_visible;
	// version 3: the OSD's options (the wrapper keeps them in games/ikaruga/options.txt). opt_seq is 0 until they
	// are set. The game reads them once, as it starts: a change is for its next start
	uint32_t opt_seq;
	uint32_t opt_width, opt_lines;   // the picture the core draws: 640, 512, 480, 400 or 320 by 240 or 480
	uint32_t opt_soft;               // the 3D textures in a picture of fewer lines: 0 sharp, 1 soft
	uint32_t opt_chain;              // the chain's box in a picture of fewer lines: 1 large, 0 as the game has it
	uint32_t opt_rotate;             // the picture's turn in quarters: 0 not, 1 to the left and 3 to the right (in a frame on
	                                 // end: the OSD's Rotate, and Rotate with Flip), 2 half way round (Flip alone)
} MisterJoyShm;

#endif
