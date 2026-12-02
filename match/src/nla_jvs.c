/* nla_jvs.c: the NAOMI library's JVS packets: what the main board sends to the I/O board. Each packet is a command
   byte, the board's port bytes (DIRC and the three outputs), the caller's two bytes, a count and the data; it goes
   out through FUN_8c025e34, the JVS transmit (the hardware: not here, a call). Some commands read the reply back:
   the sixteen input bytes (nlaInput6149) and the data after them. The poll (nla_jvs_poll) sends again while the
   transmit gives -1. */
#pragma enumsalwaysint on
#include "sdk.h"
#include "nla_jvs.h"
#include "nla_flags.h"
#include "nla_credit.h"

/* the transmit's count of 32-bit words for n bytes: the game's (n + 3 when n is negative, >> 2, + 1) */
#define JVS_COUNT(n) ((((n) < 0 ? (n) + 3 : (n)) >> 2) + 1)

/* 8C072898 nla_jvs_word_at_bafc: the word that DAT_8c13bafc points to (nothing in the program calls it: its address is
   in no branch and no literal) */
Sint32 nla_jvs_word_at_bafc(void)
{
    return *DAT_8c13bafc;
}

/* 8C0728DC nla_jvs_init_hooks: calls the hook, clears 8C13C8CC, registers LAB_8c071c40 as callback 31, calls the hook */
void nla_jvs_init_hooks(void)
{
    if (DAT_8c13bfb0)
        (*DAT_8c13bfb0)();
    DAT_8c13c8cc = 0;
    FUN_8c02498c(0x1f, LAB_8c071c40);
    if (DAT_8c13bfb0)
        (*DAT_8c13bfb0)();
}

/* 8C07291A nlaJAMMAResetRequest: sends the board's port bytes (the 0x17 command with the fixed bytes 0, 0xFF, 2, 0xF0,
   0xD9, 0) */
void nlaJAMMAResetRequest(void)
{
    Uint8 pkt[12];

    pkt[0] = 0x17;
    pkt[1] = DAT_8c13baeb;
    pkt[2] = DAT_8c13bae8;
    pkt[3] = DAT_8c13bae9;
    pkt[4] = DAT_8c13baea;
    pkt[5] = 0;
    pkt[6] = 0xFF;
    pkt[7] = 2;
    pkt[8] = 0xF0;
    pkt[9] = 0xD9;
    pkt[10] = 0;
    FUN_8c025e34(0, 0x86, 0, 0, pkt, JVS_COUNT(11));
}

/* 8C072994 nla_jvs_cmd17: the 0x17 command with the caller's two bytes and up to 12 data bytes; the transmit's answer,
   or -1 when the length is out of range (nothing is sent) */
Sint32 nla_jvs_cmd17(Uint8 p1, Uint8 p2, Sint32 len, const Uint8 *data)
{
    Uint8 pkt[68];
    Sint32 i, n;

    if (len < 0 || len > 12)
        return -1;
    pkt[0] = 0x17;
    pkt[1] = DAT_8c13baeb;
    pkt[2] = DAT_8c13bae8;
    pkt[3] = DAT_8c13bae9;
    pkt[4] = DAT_8c13baea;
    pkt[5] = p1;
    pkt[6] = p2;
    pkt[7] = (Uint8)len;
    for (i = 0; i < len; i++)
        pkt[8 + i] = data[i];
    n = 8 + len;
    return FUN_8c025e34(0, 0x86, 0, 0, pkt, JVS_COUNT(n));
}

/* 8C072A4C nlaJAMMAAcknowledgeRequest: the 0x15 command, the main board's ID byte to the I/O board */
void nlaJAMMAAcknowledgeRequest(Uint8 id)
{
    Uint8 pkt[4];

    pkt[0] = 0x15;
    pkt[1] = id;
    pkt[2] = 0;
    pkt[3] = 0;
    FUN_8c025e34(0, 0x86, 0, 0, pkt, 1);
}

/* 8C072A82 nla_jvs_reply_data: the reply's data after the sixteen input bytes (its offset 0x15) */
Uint8 *nla_jvs_reply_data(void)
{
    return FUN_8c0242f8(0)->reply + 0x15;
}

/* 8C072A94 nlaJAMMAAcknowledge2: the 0x33 command (the caller's two bytes, a count of up to 12 data bytes), sent once;
   then the reply's sixteen input bytes are kept (nlaInput6149) and its data pointer (+0x15) is returned, or -1 when
   the count is out of range */
NLA_JAMMA_ACKNOWLEDGE *nlaJAMMAAcknowledge2(int p1, int p2, int len, char *data)
{
    Uint8 pkt[68];
    Sint32 i, n;
    Uint8 *reply;

    if (len < 0 || len > 12)
        return (NLA_JAMMA_ACKNOWLEDGE *)-1;
    pkt[0] = 0x33;
    pkt[1] = DAT_8c13baeb;
    pkt[2] = DAT_8c13bae8;
    pkt[3] = DAT_8c13bae9;
    pkt[4] = DAT_8c13baea;
    pkt[5] = p1;
    pkt[6] = p2;
    pkt[7] = (Uint8)len;
    for (i = 0; i < len; i++)
        pkt[8 + i] = data[i];
    n = 8 + len;
    FUN_8c025e34(0, 0x86, 0, 0, pkt, JVS_COUNT(n));
    reply = FUN_8c0242f8(0)->reply;
    for (i = 0; i < 16; i++)
        DAT_8c13bad8[i] = reply[5 + i];
    return (NLA_JAMMA_ACKNOWLEDGE *)(reply + 0x15);
}

/* 8C072B70 nlaJAMMAAcknowledge2Double: the 0x35 command (the caller's two bytes, then up to 12 data bytes, no count byte), sent
   once; as nlaJAMMAAcknowledge2 otherwise */
NLA_JAMMA_ACKNOWLEDGE *nlaJAMMAAcknowledge2Double(int p1, int p2, int len, char *data)
{
    Uint8 pkt[68];
    Sint32 i, n;
    Uint8 *reply;

    if (len < 0 || len > 12)
        return (NLA_JAMMA_ACKNOWLEDGE *)-1;
    pkt[0] = 0x35;
    pkt[1] = DAT_8c13baeb;
    pkt[2] = DAT_8c13bae8;
    pkt[3] = DAT_8c13bae9;
    pkt[4] = DAT_8c13baea;
    pkt[5] = p1;
    pkt[6] = p2;
    for (i = 0; i < len; i++)
        pkt[7 + i] = data[i];
    n = 7 + len;
    FUN_8c025e34(0, 0x86, 0, 0, pkt, JVS_COUNT(n));
    reply = FUN_8c0242f8(0)->reply;
    for (i = 0; i < 16; i++)
        DAT_8c13bad8[i] = reply[5 + i];
    return (NLA_JAMMA_ACKNOWLEDGE *)(reply + 0x15);
}

/* 8C072C2A nla_jvs_cmd13: the 0x13 command: the caller's byte, the length and the data (up to 12 more bytes, the rest of
   the packet zero) */
void nla_jvs_cmd13(Uint8 p1, Sint32 len, const Uint8 *data)
{
    Uint8 pkt[68];
    Sint32 i, n;

    for (i = 0; i < 32; i++)
        pkt[i] = 0;
    pkt[0] = 0x13;
    pkt[1] = p1;
    pkt[2] = (Uint8)len;
    for (i = 0; i < len; i++)
        pkt[3 + i] = data[i];
    n = 3 + len;
    FUN_8c025e34(0, 0x86, 0, 0, pkt, JVS_COUNT(n));
}

/* 8C072CB0 nla_jvs_coin_read: the 0x21 command (the caller's two bytes, a count of up to 12 data bytes); the transmit's
   answer, or -1 when the count is out of range */
Sint32 nla_jvs_coin_read(Uint8 p1, Uint8 p2, Sint32 len, const Uint8 *data)
{
    Uint8 pkt[68];
    Sint32 i, n;

    if (len < 0 || len > 12)
        return -1;
    pkt[0] = 0x21;
    pkt[1] = DAT_8c13baeb;
    pkt[2] = DAT_8c13bae8;
    pkt[3] = DAT_8c13bae9;
    pkt[4] = DAT_8c13baea;
    pkt[5] = p1;
    pkt[6] = p2;
    pkt[7] = (Uint8)len;
    for (i = 0; i < len; i++)
        pkt[8 + i] = data[i];
    n = 8 + len;
    return FUN_8c025e34(0, 0x86, 0, 0, pkt, JVS_COUNT(n));
}

/* 8C072D5C nla_jvs_payout_inc: keeps the reply's sixteen input bytes, then sends the 0x31 command with the board's
   port bytes and three zeros; returns 1 */
Sint32 nla_jvs_payout_inc(void)
{
    Uint8 pkt[8];
    Sint32 i;
    Uint8 *reply;

    reply = FUN_8c0242f8(0)->reply;
    for (i = 0; i < 16; i++)
        DAT_8c13bad8[i] = reply[5 + i];
    pkt[0] = 0x31;
    pkt[1] = DAT_8c13baeb;
    pkt[2] = DAT_8c13bae8;
    pkt[3] = DAT_8c13bae9;
    pkt[4] = DAT_8c13baea;
    pkt[5] = 0;
    pkt[6] = 0;
    pkt[7] = 0;
    FUN_8c025e34(0, 0x86, 0, 0, pkt, 2);
    return 1;
}

/* 8C072DD2 nla_jvs_poll: waits for the I/O board's answer (the 0x82 poll, again while the transmit gives -1), with the
   hook before each try and twice after; then copies the reply's 28 bytes at +4 and the 28 at +0x24 to dst; 0 */
Sint32 nla_jvs_poll(Uint8 *dst)
{
    Sint32 i, r, arg;
    Uint8 *reply;

    arg = (Sint32)dst;
    do {
        if (DAT_8c13bfb0)
            (*DAT_8c13bfb0)(arg);
        r = FUN_8c025e34(0, 0x82, 0, 0, 0, 0);
        arg = r;
    } while (r == -1);
    if (DAT_8c13bfb0)
        (*DAT_8c13bfb0)(r);
    if (DAT_8c13bfb0)
        (*DAT_8c13bfb0)(r);
    reply = FUN_8c0242f8(0)->reply;
    for (i = 0; i < 28; i++)
        dst[i] = reply[4 + i];
    for (i = 0; i < 28; i++)
        dst[28 + i] = reply[36 + i];
    return 0;
}

/* 8C072E80 nla_jvs_id_read: the port bytes (DIRC 0x77, the outputs 0), the 0x31 command three times with the hook
   between, the poll, and the I/O board's ID string kept at 8C13C9DC (128 bytes, up to its NUL) */
void nla_jvs_id_read(void)
{
    Uint8 buf[148];
    Sint32 i;

    DAT_8c13bae8 = 0;
    DAT_8c13bae9 = 0;
    DAT_8c13baea = 0;
    DAT_8c13baeb = 0x77;
    FUN_8c0716d6();
    nla_jvs_payout_inc();
    FUN_8c0716d6();
    nla_jvs_payout_inc();
    FUN_8c0716d6();
    nla_jvs_poll(buf);
    for (i = 0; i < 128; i++)
        DAT_8c13c9dc[i] = 0;
    for (i = 0; i < 128; i++) {
        DAT_8c13c9dc[i] = buf[i];
        if (buf[i] == 0)
            break;
    }
}

/* 8C072EF6 nla_jvs_state_out: the library's 56 words (8C13BECC) copied to the packet's buffer (at its +8) */
void nla_jvs_state_out(void)
{
    Sint32 *dst = (Sint32 *)(DAT_8c13baf0 + 8);
    Sint32 i;

    for (i = 0; i < 56; i++)
        dst[i] = DAT_8c13becc[i];
}

/* 8C072F12 nla_jvs_state_in: the reverse of nla_jvs_state_out: the packet's 56 words (at +8) back to the library */
void nla_jvs_state_in(void)
{
    Sint32 *src = (Sint32 *)(DAT_8c13baf0 + 8);
    Sint32 i;

    for (i = 0; i < 56; i++)
        DAT_8c13becc[i] = src[i];
}

/* 8C072F2E nla_thunk_8c0710fc: a jump to FUN_8c0710fc */
void nla_thunk_8c0710fc(void)
{
    FUN_8c0710fc();
}

/* 8C07309E nla_set_up_settings: the flags and the credit settings' tables set up (FUN_8c0711dc, FUN_8c0711ea), then the
   set-up that reads the board, with the system flags' first word (FUN_8c072f60, hardware) */
void nla_set_up_settings(void)
{
    FUN_8c0711dc(&DAT_8c13bd80);
    FUN_8c0711ea(&DAT_8c13bd94);
    FUN_8c072f60(DAT_8c13bd80.Country, 1);
}

/* 8C0730BA nla_board_setup: the board check (8C072854), a jump to FUN_8c0710fc, FUN_8c0711dc(8C13BD80), FUN_8c0711ea(8C13BD94)
   (the library's own) */
void nla_board_setup(void)
{
    FUN_8c072854();
    nla_thunk_8c0710fc();
    FUN_8c0711dc(&DAT_8c13bd80);
    FUN_8c0711ea(&DAT_8c13bd94);
}

/* 8C0731FC: a jump to FUN_8c070fba, with the arguments it reads (r4, r5) */
void nla_tail_8c070fba(Sint32 a, Sint32 b)
{
    FUN_8c070fba(a, b);
}

/* 8C073214: calls FUN_8c070f54, then jumps to FUN_8c070d8c */
void nla_tail_8c070f54(void)
{
    FUN_8c070f54();
    FUN_8c070d8c();
}

/* 8C073222: a jump to FUN_8c070b62, with the arguments it reads (r4, r5) */
void nla_tail_8c070b62(Sint32 a, Sint32 b)
{
    FUN_8c070b62(a, b);
}

/* 8C073228: a jump to FUN_8c070c08 */
void nla_tail_8c070c08(void)
{
    FUN_8c070c08();
}

/* 8C07322E: a jump to FUN_8c070fb6 */
void nla_tail_8c070fb6(void)
{
    FUN_8c070fb6();
}
