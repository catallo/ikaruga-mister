/* nlc_jamma_old.c: the NAOMI library's old JAMMA read (Sega's nlajmold.c, the prototype boards with a JAMMA connector):
   the board's port inputs (the 16 bytes the Maple reply left in nlaInput6149) are turned into a JAMMA I/O board's
   input for node 0 (the switches, the coins, the test and service), and the credits' coin and service bits are given
   back (nlaJAMMAOldRead). The reply itself is read by the library's own routine (nlaOldJAMMAAccess, FUN_8c072d5c,
   beyond this file: the Maple bus). */
#include "nlc_jamma.h"

#define NLC_IOAP_1P_PUSH1 0     /* the port bits (the board's input port, inverted by the read) */
#define NLC_IOAP_1P_PUSH2 1
#define NLC_IOAP_1P_PUSH3 2
#define NLC_IOAP_1P_PUSH4 3
#define NLC_IOAP_1P_DOWN 4
#define NLC_IOAP_1P_UP 5
#define NLC_IOAP_1P_RIGHT 6
#define NLC_IOAP_1P_LEFT 7
#define NLC_IOAP_2P_PUSH1 0
#define NLC_IOAP_2P_PUSH2 1
#define NLC_IOAP_2P_PUSH3 2
#define NLC_IOAP_2P_PUSH4 3
#define NLC_IOAP_2P_DOWN 4
#define NLC_IOAP_2P_UP 5
#define NLC_IOAP_2P_RIGHT 6
#define NLC_IOAP_2P_LEFT 7
#define NLC_IOAP_COIN1 0
#define NLC_IOAP_COIN2 1
#define NLC_IOAP_TEST 2
#define NLC_IOAP_SERVICE 3
#define NLC_IOAP_1P_START 4
#define NLC_IOAP_2P_START 5
#define NLC_IOAP_1P_PUSH5 6
#define NLC_IOAP_2P_PUSH5 7

/* the old JAMMA's port read (the Maple bus: the reply's 16 bytes go to nlaInput6149): the library's (Ghidra's name) */
int FUN_8c072d5c(void);
extern unsigned char nlaInput6149[16];                /* 8C13BAD8: the main board's port inputs */

/* 8C074A50: nlaJAMMAOldRead: the old JAMMA's ports read (the inputs are active low, so they are inverted), and node 0's
   input made from them: the switches of two players (the port bits), the coins, the test and service, and the
   two read commands' indexes (switch at 0, coin at 6, analog at 11) set for node 0. creditio gets the coin bits (the
   coins of the two chutes) and the service bit of the credit service */
void nlaJAMMAOldRead(int node, int *creditio, int *coinin)
{
    unsigned char in0, in1, in2;

    FUN_8c072d5c();

    in0 = nlaInput6149[0];
    in1 = nlaInput6149[1];
    in2 = nlaInput6149[2];
    in0 = ~in0;
    in1 = ~in1;
    in2 = ~in2;

    nlaJAMMAAcknowledgeIndex[0][NLA_JAMMA_COMMAND_SWITCH_READ] = (char *)0;
    nlaJAMMAAcknowledgeIndex[0][NLA_JAMMA_COMMAND_COIN_READ] = (char *)6;
    nlaJAMMAAcknowledgeIndex[0][NLA_JAMMA_COMMAND_ANALOG_READ] = (char *)11;

    nlaJAMMAInput[0][0] = 1;
    nlaJAMMAInput[0][1] = ((in2 & (1 << NLC_IOAP_TEST)) >> NLC_IOAP_TEST) << _NLAJ_SYSTEM_IN_TEST;
    nlaJAMMAInput[0][2] =
        (((in2 & (1 << NLC_IOAP_1P_START)) >> NLC_IOAP_1P_START) << _NLAJ_SW_IN_START) |
        (((in2 & (1 << NLC_IOAP_SERVICE)) >> NLC_IOAP_SERVICE) << _NLAJ_SW_IN_SERVICE) |
        (((in0 & (1 << NLC_IOAP_1P_UP)) >> NLC_IOAP_1P_UP) << _NLAJ_SW_IN_UP) |
        (((in0 & (1 << NLC_IOAP_1P_DOWN)) >> NLC_IOAP_1P_DOWN) << _NLAJ_SW_IN_DOWN) |
        (((in0 & (1 << NLC_IOAP_1P_LEFT)) >> NLC_IOAP_1P_LEFT) << _NLAJ_SW_IN_LEFT) |
        (((in0 & (1 << NLC_IOAP_1P_RIGHT)) >> NLC_IOAP_1P_RIGHT) << _NLAJ_SW_IN_RIGHT) |
        (((in0 & (1 << NLC_IOAP_1P_PUSH1)) >> NLC_IOAP_1P_PUSH1) << _NLAJ_SW_IN_PUSH1) |
        (((in0 & (1 << NLC_IOAP_1P_PUSH2)) >> NLC_IOAP_1P_PUSH2) << _NLAJ_SW_IN_PUSH2);
    nlaJAMMAInput[0][3] =
        (((in0 & (1 << NLC_IOAP_1P_PUSH3)) >> NLC_IOAP_1P_PUSH3) << _NLAJ_SW_IN_PUSH3) |
        (((in0 & (1 << NLC_IOAP_1P_PUSH4)) >> NLC_IOAP_1P_PUSH4) << _NLAJ_SW_IN_PUSH4) |
        (((in2 & (1 << NLC_IOAP_1P_PUSH5)) >> NLC_IOAP_1P_PUSH5) << _NLAJ_SW_IN_PUSH5);
    nlaJAMMAInput[0][4] =
        (((in2 & (1 << NLC_IOAP_2P_START)) >> NLC_IOAP_2P_START) << _NLAJ_SW_IN_START) |
        (((in2 & (1 << NLC_IOAP_SERVICE)) >> NLC_IOAP_SERVICE) << _NLAJ_SW_IN_SERVICE) |
        (((in1 & (1 << NLC_IOAP_2P_UP)) >> NLC_IOAP_2P_UP) << _NLAJ_SW_IN_UP) |
        (((in1 & (1 << NLC_IOAP_2P_DOWN)) >> NLC_IOAP_2P_DOWN) << _NLAJ_SW_IN_DOWN) |
        (((in1 & (1 << NLC_IOAP_2P_LEFT)) >> NLC_IOAP_2P_LEFT) << _NLAJ_SW_IN_LEFT) |
        (((in1 & (1 << NLC_IOAP_2P_RIGHT)) >> NLC_IOAP_2P_RIGHT) << _NLAJ_SW_IN_RIGHT) |
        (((in1 & (1 << NLC_IOAP_2P_PUSH1)) >> NLC_IOAP_2P_PUSH1) << _NLAJ_SW_IN_PUSH1) |
        (((in1 & (1 << NLC_IOAP_2P_PUSH2)) >> NLC_IOAP_2P_PUSH2) << _NLAJ_SW_IN_PUSH2);
    nlaJAMMAInput[0][5] =
        (((in1 & (1 << NLC_IOAP_2P_PUSH3)) >> NLC_IOAP_2P_PUSH3) << _NLAJ_SW_IN_PUSH3) |
        (((in1 & (1 << NLC_IOAP_2P_PUSH4)) >> NLC_IOAP_2P_PUSH4) << _NLAJ_SW_IN_PUSH4) |
        (((in2 & (1 << NLC_IOAP_2P_PUSH5)) >> NLC_IOAP_2P_PUSH5) << _NLAJ_SW_IN_PUSH5);
    nlaJAMMAInput[0][6] = 1;
    nlaJAMMAInput[0][7] = 0;
    nlaJAMMAInput[0][8] = ((in2 & (1 << NLC_IOAP_COIN1)) >> NLC_IOAP_COIN1);
    nlaJAMMAInput[0][9] = 0;
    nlaJAMMAInput[0][10] = ((in2 & (1 << NLC_IOAP_COIN2)) >> NLC_IOAP_COIN2);
    nlaJAMMAInput[0][11] = 1;
    nlaJAMMAInput[0][12] = nlaInput6149[8];
    nlaJAMMAInput[0][13] = 0;
    nlaJAMMAInput[0][14] = nlaInput6149[9];
    nlaJAMMAInput[0][15] = 0;
    nlaJAMMAInput[0][16] = nlaInput6149[10];
    nlaJAMMAInput[0][17] = 0;
    nlaJAMMAInput[0][18] = nlaInput6149[11];
    nlaJAMMAInput[0][19] = 0;
    nlaJAMMAInput[0][20] = nlaInput6149[12];
    nlaJAMMAInput[0][21] = 0;
    nlaJAMMAInput[0][22] = nlaInput6149[13];
    nlaJAMMAInput[0][23] = 0;
    nlaJAMMAInput[0][24] = nlaInput6149[14];
    nlaJAMMAInput[0][25] = 0;
    nlaJAMMAInput[0][26] = nlaInput6149[15];
    nlaJAMMAInput[0][27] = 0;

    *creditio = ((((in2 & ((1 << NLC_IOAP_COIN2) | (1 << NLC_IOAP_COIN1))) >> NLC_IOAP_COIN1) << 0) |
                 (((in2 & (1 << NLC_IOAP_SERVICE)) >> NLC_IOAP_SERVICE) << _NLAC_SW_SERVICE1));
}
