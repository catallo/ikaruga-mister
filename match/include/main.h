/* main.h: the program's start, the sound driver and the inputs (match/src/main.c) */
#ifndef MAIN_H
#define MAIN_H

#include "sdk.h"

/* Sega's NAOMI library (<nlam.h>, <nlajamma.h>, which <shinobi.h> includes). Its routines and variables are
   not in names_sdk.tsv yet, so Sega's names stand for Ghidra's here; when they are named these lines go. */
extern int DAT_8c13ca8c;
extern NLA_JAMMA_INFO DAT_8c13ca94[NLA_MAX_JAMMA];
extern char DAT_8c13df68[NLA_MAX_JAMMA][NLA_MAX_JAMMA_INPUT];
extern char *DAT_8c141d68[NLA_MAX_JAMMA][NLA_MAX_JAMMA_COMMAND];
extern unsigned char DAT_8c13bad8[];
#define nlaJAMMANodes               DAT_8c13ca8c
#define nlaJAMMAInfo                DAT_8c13ca94
#define nlaJAMMAInput               DAT_8c13df68
#define nlaJAMMAAcknowledgeIndex    DAT_8c141d68
#define nlaInput6149                DAT_8c13bad8

typedef struct Pad {                /* a player's buttons, 0x34 bytes (game_init allocates two) */
    Uint32 unk_00;
    Uint32 unk_04;
    Uint32 on;                      /* held now: PAD_ bits */
    Uint32 off;                     /* not held now */
    Uint32 pressed;                 /* went down this frame */
    Uint32 released;                /* went up this frame */
    Uint8 unk_18[0x1C];
} Pad;

#define PAD_B3      0x01
#define PAD_B2      0x02
#define PAD_B1      0x04
#define PAD_START   0x08
#define PAD_UP      0x10
#define PAD_DOWN    0x20
#define PAD_LEFT    0x40
#define PAD_RIGHT   0x80

typedef struct Switch {             /* a switch of the cabinet (test, service), as sw_edges_q keeps it */
    Uint8 on;                       /* 1 while held */
    Uint8 off;                      /* 1 while not */
    Uint8 pressed;                  /* 1 on the frame it goes down */
    Uint8 released;                 /* 1 on the frame it goes up */
} Switch;

extern Sint32 main_quit_ok;         /* main sets it to 1; while it is 0 the frame loop would not end */
extern Sint32 main_quit;            /* not 0: leave the frame loop (the test switch, the disc's tray, mode_frame) */
extern Sint8 *main_tex_buf;         /* 0x80000 bytes for nuInitTextureBuffer */
extern NJS_TEXSYSTEM *main_tex_sys; /* 0x480 of them */
extern NJS_TEXMANAGE *main_tex_manage;  /* 0x480 of them */
extern NJS_VERTEX_BUF *main_vertex_buf; /* 0x1000 of them for njInit3D */
extern NJS_MATRIX *main_matrix_buf; /* 32 for njInitMatrix */
extern NJS_VERTEXBUFFER_INFO main_vb_info;
extern Uint16 jvs_coins[256];       /* each coin slot's counter, from the JVS board */
extern Uint8 jvs_switches_q[4][16]; /* each player's switch bytes, from the JVS board */
extern Uint8 jvs_system;            /* the JVS board's system switches (0x80: test) */

void main(void);
void snd_load_driver(void);
void snd_finish(void);
void jvs_read(void);
Uint8 pad_read(Uint8 player);
void sw_edges_q(void);

#endif
