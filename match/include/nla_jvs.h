/* nla_jvs.h: the NAOMI library's JVS packets (match/src/nla_jvs.c): the commands the main board sends to the I/O
   board (0x13, 0x15, 0x17, 0x21, 0x31, 0x33, 0x35), the reply they read, and the board's ports. The transmit itself
   (FUN_8c025e34) is the Maple/JVS hardware, not in this file: every packet goes through it. */
#ifndef NLA_JVS_H
#define NLA_JVS_H

#include "sdk.h"

typedef struct {                    /* a JVS port's record (FUN_8c0242f8 gives one), 24 bytes */
    Uint8 unk_00[8];
    Uint8 *reply;                   /* +8: the reply the last command got (its data at +5 and +0x15) */
    Uint8 unk_0C[12];
} NLA_JVS_PORT;

extern Uint8 DAT_8c13baeb;          /* the NAOMI board's output DIRC (0x77 by default), the first byte of the ports */
extern Uint8 DAT_8c13bae8;          /* the board's output bytes: the three after DIRC (0 at start) */
extern Uint8 DAT_8c13bae9;
extern Uint8 DAT_8c13baea;
extern Uint8 DAT_8c13bad8[16];      /* nlaInput6149: the main board's port inputs (copied from each reply, +5) */
extern Uint8 *DAT_8c13baf0;         /* the packet state's buffer: its state goes at +8 */
extern Sint32 DAT_8c13becc[56];     /* the credit backup record (NLA_BACKUP_CREDIT: 56 words), copied to the packet */
extern char DAT_8c13c9dc[128];      /* the I/O board's ID string (read at start) */
extern Sint32 DAT_8c13c8cc;
extern void (*DAT_8c13bfb0)();      /* a hook called while a JVS answer is awaited (0: none) */
extern void LAB_8c071c40(void);     /* the callback FUN_8c0728dc registers (number 31) */
extern Sint32 *DAT_8c13bafc;        /* a pointer: nla_jvs_word_at_bafc reads the word it points to (nothing calls that) */

Sint32 FUN_8c025e34(Sint32 a, Sint32 b, Sint32 c, Sint32 d, void *buf, Sint32 n);   /* the JVS transmit (hardware) */
NLA_JVS_PORT *FUN_8c0242f8(Sint32 port);
void FUN_8c02498c(Sint32 n, void *p);
void FUN_8c0716d6(void);            /* calls the hook twice */
void FUN_8c0710fc(void);
void FUN_8c0711dc(void *p);
void FUN_8c0711ea(void *p);
int FUN_8c072854(void);             /* the boot ROM's board check (hardware: the board's registers) */
void FUN_8c0711dc(void *p);
void FUN_8c0711ea(void *p);
void FUN_8c072f60(Sint32 a, Sint32 b);   /* the set-up that reads the board (hardware) */
void FUN_8c070f54(void);
void FUN_8c070d8c(void);
void FUN_8c070b62(Sint32 a, Sint32 b);
void FUN_8c070c08(void);
void FUN_8c070fb6(void);
void FUN_8c070fba(Sint32 a, Sint32 b);

Sint32 nla_jvs_word_at_bafc(void);
void nla_set_up_settings(void);
void nla_jvs_init_hooks(void);
void nlaJAMMAResetRequest(void);
Sint32 nla_jvs_cmd17(Uint8 p1, Uint8 p2, Sint32 len, const Uint8 *data);
void nlaJAMMAAcknowledgeRequest(Uint8 id);
Uint8 *nla_jvs_reply_data(void);
/* nlaJAMMAAcknowledge2, nlaJAMMAAcknowledge2Double: declared by nlam.h */
void nla_jvs_cmd13(Uint8 p1, Sint32 len, const Uint8 *data);
Sint32 nla_jvs_coin_read(Uint8 p1, Uint8 p2, Sint32 len, const Uint8 *data);
Sint32 nla_jvs_payout_inc(void);
Sint32 nla_jvs_poll(Uint8 *dst);
void nla_jvs_id_read(void);
void nla_jvs_state_out(void);
void nla_jvs_state_in(void);
void nla_thunk_8c0710fc(void);
void nla_board_setup(void);
void nla_tail_8c070fba(Sint32 a, Sint32 b);
void nla_tail_8c070f54(void);
void nla_tail_8c070b62(Sint32 a, Sint32 b);
void nla_tail_8c070c08(void);
void nla_tail_8c070fb6(void);

#endif
