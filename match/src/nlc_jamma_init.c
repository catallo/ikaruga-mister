/* nlc_jamma_init.c: the NAOMI library's JAMMA start (Sega's nlajamma.c): the wait between the JVS accesses
   (jammaAccessWait), the coin counts read at the start (nlaCoinGetAll), the search for the I/O boards (nlaJAMMASearchNodes:
   each board is given its address), the check of one board (nlaJAMMAFunctionCheck: its ID, versions, and the
   functions it has, which make its automatic commands) and nlaJAMMAInit, which clears the library's tables, searches,
   checks, sends the automatic commands and reads the boards once. The Maple bus's requests and acknowledges are the
   library's own, beyond this file (Ghidra's names; they touch the hardware). */
#include "nlc_jamma.h"

/* the Maple bus's routines (the library's names: nlaJAMMAResetRequest, nlaJAMMARequest,
   nlaJAMMAAcknowledgeRequest, nlaJAMMAAcknowledge, nlaJAMMAAutoCommandEntry, nlaJAMMAAutoCommandHeadRequest,
   nlaInitOldJAMMA, nlaJAMMAOldRead) */
void nlaJAMMAResetRequest(void);
int FUN_8c072994(int id, int node, int bytes, char *com);
void nlaJAMMAAcknowledgeRequest(int id);
NLA_JAMMA_ACKNOWLEDGE *FUN_8c072a82(int id);
int FUN_8c072c2a(int node, int bytes, char *command);
int FUN_8c072cb0(int id, int node, int bytes, char *command);
void nlaJAMMANoNodeInfo(void);
void FUN_8c074a50(int node, int *servsw, int *coinin);
/* the WAIT_V_SYNC of the NAOMI's build: the SDK's kmWaitVBlank */
void kmWaitVBlank(void);

/* 8C073F6A: jammaAccessWait: the NAOMI's JVS accesses are kept two vertical blanks apart */
void jammaAccessWait(void)
{
    kmWaitVBlank();
    kmWaitVBlank();
}

/* one request to a board and its acknowledge, as the game's code has it at each place: the wait, the request, the
   wait, the acknowledge requested, the wait, the acknowledge read (into ack) */
#define NLC_JAMMA_ASK(ack, node, req, bytes) \
    do { jammaAccessWait(); FUN_8c072994(0, (node), (bytes), (req)); jammaAccessWait(); \
         nlaJAMMAAcknowledgeRequest(0); jammaAccessWait(); (ack) = FUN_8c072a82(0); } while (0)

/* 8C073F78: nlaCoinGetAll: at start, each board that has coin chutes is asked for its coins (command 0x21) until its
   acknowledge is good and its report is OK; the counts are kept as the old counts, without the coin errors' bits */
static void nlaCoinGetAll(void)
{
    NLA_JAMMA_ACKNOWLEDGE *ack;
    NLA_JAMMA_INFO *inf;
    unsigned char *src;
    char jammareq[16];
    int report;
    int coin;
    int flag;
    int retry;
    int i, j;

    for (i = 1; i <= nlaJAMMANodes; i++) {
        inf = &nlaJAMMAInfo[i];
        if (inf->Coin == 0)
            continue;
        retry = 100;
        while (retry != 0) {
            jammareq[0] = NLA_JAMMA_COMMAND_COIN_READ;
            jammareq[1] = inf->Coin;
            NLC_JAMMA_ASK(ack, i, jammareq, 2);
            flag = nlaJAMMAAcknowledgeCheckSub2(i, inf, ack);
            if (flag != NLAJ_FAIL) {
                src = (unsigned char *)&ack->Report;
                report = *src++;
                if (report == NLA_JAMMA_REPORT_OK) {
                    for (j = 0; (j < inf->Coin) && (j < NLAC_MAX_SWITCH); j++) {
                        coin = ((*(src + 0) << 8) | *(src + 1) << 0);
                        coin &= ~NLAJ_JAMMA_COIN_BUSY;
                        nlaJAMMACoinOld[i][j] = coin;
                        src += 2;
                    }
                    retry = 0;
                }
            }
        }
    }
}

/* 8C074098: nlaJAMMASearchNodes: the boards are reset twice and given their addresses 1, 2 ... in turn (command 0xF1);
   each one answers, and the search ends at the first whose SENSE line is at 0 V (then its address is the count).
   Returns -2 if an acknowledge is missing, -1 if one is bad, else the number of boards (0 if all 31 answered) */
int nlaJAMMASearchNodes(void)
{
    NLA_JAMMA_ACKNOWLEDGE *ack;
    char req[4];
    int adr;

    jammaAccessWait();
    nlaJAMMAResetRequest();
    jammaAccessWait();
    nlaJAMMAResetRequest();
    for (adr = 0; adr < 120; adr++)
        kmWaitVBlank();
    for (adr = 1; adr <= NLA_MAX_JAMMA; adr++) {
        req[0] = NLA_JAMMA_COMMAND_ADDRESS_SET;
        req[1] = adr;
        jammaAccessWait();
        FUN_8c072994(0, 0xff, 2, req);
        jammaAccessWait();
        nlaJAMMAAcknowledgeRequest(0);
        jammaAccessWait();
        ack = FUN_8c072a82(0);
        if (ack == 0)
            return -2;
        else if ((ack->AckStatus != NLA_JAMMA_ACK_OK) ||
                 (ack->Status != NLA_JAMMA_STATUS_OK) ||
                 (ack->PacketByte == 0))
            return -1;
        if (ack->SenseStatus == (char)NLA_JAMMA_SENSE_00V)
            break;
    }
    if (adr == 32)
        return 0;
    return adr;
}

/* 8C07416C: nlaJAMMAFunctionCheck: one board's ID (its string: the first Byte-3 bytes of the data), its command format,
   video standard and communication versions, and its functions list (a record of four bytes: a type and three values,
   until a zero type). Each function adds its automatic command (up to 32 bytes) and sets the board's counts. Returns
   NLAJ_SUCCESS, or the failed acknowledge's flag */
int nlaJAMMAFunctionCheck(int node)
{
    NLA_JAMMA_ACKNOWLEDGE *ack;
    NLA_JAMMA_INFO *inf;
    int i, flag;
    int p0, p1, p2, p3;
    char jammareq[16];
    char *data;
    char *autocom;

    inf = &nlaJAMMAInfo[node];

    jammareq[0] = NLA_JAMMA_COMMAND_IO_ID;
    NLC_JAMMA_ASK(ack, node, jammareq, 1);
    flag = nlaJAMMAAcknowledgeCheckSub2(node, inf, ack);
    if (flag == NLAJ_FAIL)
        return flag;
    data = &ack->Data;
    for (i = 0; i < (ack->Byte - 3); i++)
        nlaJAMMAInfo[node].IDCode[i] = *data++;

    jammareq[0] = NLA_JAMMA_COMMAND_COMMAND_REV;
    NLC_JAMMA_ASK(ack, node, jammareq, 1);
    flag = nlaJAMMAAcknowledgeCheckSub2(node, inf, ack);
    if (flag == NLAJ_FAIL)
        return flag;
    data = &ack->Data;
    nlaJAMMAInfo[node].CommandFormatVersion = *data++;

    jammareq[0] = NLA_JAMMA_COMMAND_JV_REV;
    NLC_JAMMA_ASK(ack, node, jammareq, 1);
    flag = nlaJAMMAAcknowledgeCheckSub2(node, inf, ack);
    if (flag == NLAJ_FAIL)
        return flag;
    data = &ack->Data;
    nlaJAMMAInfo[node].VideoStandardVersion = *data++;

    jammareq[0] = NLA_JAMMA_COMMAND_COMMUNICATION_REV;
    NLC_JAMMA_ASK(ack, node, jammareq, 1);
    flag = nlaJAMMAAcknowledgeCheckSub2(node, inf, ack);
    if (flag == NLAJ_FAIL)
        return flag;
    data = &ack->Data;
    nlaJAMMAInfo[node].CommunicationVersion = *data++;

    jammareq[0] = NLA_JAMMA_COMMAND_FUNCTION_CHECK;
    NLC_JAMMA_ASK(ack, node, jammareq, 1);
    flag = nlaJAMMAAcknowledgeCheckSub2(node, inf, ack);
    if (flag == NLAJ_FAIL)
        return flag;
    autocom = &nlaJAMMAAutoCommand[node][0];
    for (i = 0; i < NLA_MAX_JAMMA_AUTO_COMMAND; i++)
        *autocom++ = 0;
    autocom = &nlaJAMMAAutoCommand[node][0];
    data = &ack->Data;
    while ((int)*data != 0) {
        p0 = (int)*data++;
        p1 = (int)*data++;
        p2 = (int)*data++;
        p3 = (int)*data++;
        switch (p0) {
        case 0x00:
            break;
        case 0x01:
            nlaJAMMAInfo[node].Switch[NLA_JAMMA_SWITCH_PLAYERS] = p1;
            nlaJAMMAInfo[node].Switch[NLA_JAMMA_SWITCH_SWITCHES] = p2;
            if (p2 == 0)
                p2 = 0;
            else
                p2 = ((p2 - 1) / 8) + 1;
            nlaJAMMAInfo[node].Switch[NLA_JAMMA_SWITCH_BYTES] = p2;
            if (p1 != 0) {
                *autocom++ = NLA_JAMMA_COMMAND_SWITCH_READ;
                *autocom++ = p1;
                *autocom++ = p2;
            } else {
                *autocom++ = NLA_JAMMA_COMMAND_SWITCH_READ;
                *autocom++ = 0;
                *autocom++ = 0;
            }
            break;
        case 0x02:
            nlaJAMMAInfo[node].Coin = p1;
            if (p1 != 0) {
                *autocom++ = NLA_JAMMA_COMMAND_COIN_READ;
                *autocom++ = p1;
            }
            break;
        case 0x03:
            nlaJAMMAInfo[node].Analog = p1;
            if (p1 != 0) {
                *autocom++ = NLA_JAMMA_COMMAND_ANALOG_READ;
                *autocom++ = p1;
            }
            break;
        case 0x04:
            nlaJAMMAInfo[node].Rotary = p1;
            if (p1 != 0) {
                *autocom++ = NLA_JAMMA_COMMAND_ROTARY_READ;
                *autocom++ = p1;
            }
            break;
        case 0x05:
            nlaJAMMAInfo[node].Keycode = 1;
            *autocom++ = NLA_JAMMA_COMMAND_KEY_CODE_READ;
            break;
        case 0x06:
            nlaJAMMAInfo[node].Screen[0] = p1;
            nlaJAMMAInfo[node].Screen[1] = p2;
            nlaJAMMAInfo[node].Screen[2] = p3;
            if ((p1 != 0) && (p2 != 0) && (p3 != 0)) {
                *autocom++ = NLA_JAMMA_COMMAND_SCREEN_READ;
                *autocom++ = 1;
            }
            break;
        case 0x10:
            nlaJAMMAInfo[node].Card = p1;
            break;
        case 0x11:
            nlaJAMMAInfo[node].Hopper = p1;
            if (p1 != 0) {
                *autocom++ = NLA_JAMMA_COMMAND_HOPPER_READ;
                *autocom++ = p1;
            }
            break;
        case 0x12:
            nlaJAMMAInfo[node].Driver = p1;
            break;
        case 0x14:
            nlaJAMMAInfo[node].Character[0] = p1;
            nlaJAMMAInfo[node].Character[1] = p2;
            break;
        case 0x15:
            nlaJAMMAInfo[node].Backup = 1;
            break;
        default:
            break;
        }
    }
    nlaJAMMAAutoCommandBytes[node] = (int)(autocom - &nlaJAMMAAutoCommand[node][0]);
    return NLAJ_SUCCESS;
}

/* 8C0744AC: nlaJAMMAInit: the library's tables and the boards' information cleared (the old coin counts at -1 for the
   flags), the boards searched (three tries), each board that is there checked (ten tries), its automatic command
   sent, the coins read (nlaCoinGetAll), and then the boards read once or twice: one board (two reads), two boards
   (one double read, twice), or the old JAMMA when there is none (nlaInitOldJAMMA and a read). More than two boards
   are checked but not read */
void nlaJAMMAInit(void)
{
    char *tmp;
    int size;
    int i, j;
    int nodes;
    int servsw[2];
    int coinin[NLAC_MAX_SWITCH][2];
    int flag;

    nlaSystemBackupUpdateFlag = 0;
    nlaJAMMAErrorAcknowledge = 0;
    nlaJAMMAErrorReport = 0;
    for (i = 0; i < NLA_MAX_JAMMA; i++) {
        for (j = 0; j < 8; j++) {
            nlaJAMMAAcknowError[i][j] = 0;
            nlaJAMMAStatusError[i][j] = 0;
        }
    }
    for (i = 0; i < NLA_MAX_JAMMA; i++) {
        for (j = 0; j < NLAC_MAX_SWITCH; j++) {
            nlaJAMMACoinOld[i][j] = 0;
            nlaJAMMACoinFlg[i][j] = -1;
        }
    }
    nlaJAMMAPrimaryNode = 0;
    for (i = 0; i < NLA_MAX_JAMMA; i++) {
        size = sizeof(NLA_JAMMA_INFO);
        tmp = (char *)&nlaJAMMAInfo[i];
        while (size--)
            *tmp++ = 0;
        nlaJAMMAInfo[i].node = i;
        nlaJAMMAAutoCommandBytes[i] = 0;
        nlaJAMMAAddCommandBytes[i] = 0;
        for (j = 0; j < NLA_MAX_JAMMA_COMMAND; j++)
            nlaJAMMAAcknowledgeIndex[i][j] = (char *)-1;
    }
    for (i = 0; i < NLA_MAX_JAMMA; i++) {
        size = NLA_MAX_JAMMA_INPUT;
        tmp = (char *)&nlaJAMMAInput[i][0];
        while (size--)
            *tmp++ = 0;
    }
    for (i = 0; i < 3; i++) {
        nodes = nlaJAMMASearchNodes();
        if (nodes >= 1)
            break;
    }
    if (nodes < 1)
        nlaJAMMANodes = 0;
    else
        nlaJAMMANodes = nodes;
    for (i = 1; i <= nodes; i++) {
        for (j = 0; j < 10; j++) {
            flag = nlaJAMMAFunctionCheck(i);
            if (flag == NLAJ_SUCCESS)
                break;
        }
    }
    for (i = 1; i <= nodes; i++) {
        if (nlaJAMMAAutoCommandBytes[i] != 0) {
            jammaAccessWait();
            FUN_8c072c2a(i, nlaJAMMAAutoCommandBytes[i], &nlaJAMMAAutoCommand[i][0]);
            jammaAccessWait();
            nlaJAMMAKeepCommandHead(i, 0, 0);
            FUN_8c072cb0(0, i, 0, 0);
        }
    }
    nlaCoinGetAll();
    if (nodes < 1) {
        nlaJAMMANoNodeInfo();
        jammaAccessWait();
        FUN_8c074a50(0, &servsw[0], coinin[0]);
    } else if (nodes == 1) {
        jammaAccessWait();
        nlaJAMMARead(1, &servsw[0], coinin[0]);
        jammaAccessWait();
        nlaJAMMARead(1, &servsw[0], coinin[0]);
        jammaAccessWait();
    } else if (nodes == 2) {
        jammaAccessWait();
        nlaJAMMAReadDouble(2, &servsw[1], coinin[1], 1, &servsw[0], coinin[0]);
        jammaAccessWait();
        nlaJAMMAReadDouble(2, &servsw[1], coinin[1], 1, &servsw[0], coinin[0]);
        jammaAccessWait();
    }
}
