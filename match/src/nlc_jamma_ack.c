/* nlc_jamma_ack.c: the NAOMI library's JAMMA acknowledge parsing (Sega's nlajamma.c): the index of each command's
   answer in the report (nlaJAMMAMakeAcknowledgeIndex), the command bytes kept for the acknowledge (nlaJAMMAKeepCommandHead),
   the acknowledge's checks and the copy of its report (nlaJAMMAAcknowledgeCheckSub, and the check alone,
   nlaJAMMAAcknowledgeCheckSub2), and the reading of the coins and the service switches from the report
   (nlaJAMMACheckCoinCount, nlaJAMMACheckServiceButton). The command table's handlers (nlaJAMMAAckFunctionTable) are
   the library's own, beyond this file. */
#include "nlc_jamma.h"

#define NLC_COIN_DEC_LIMIT 0x1000       /* COIN_DEC_LIMIT: a count above this is paid out by a decrement command */

/* 8C073924: nlaJAMMAMakeAcknowledgeIndex: walks the command bytes (com) against the report (ack, byte bytes): each
   command's handler (nlaJAMMAAckFunctionTable) reads its answer and the offset of it in the report is recorded for
   the command. Returns NLAJ_SUCCESS if every handler returns 1, else counts a REPORT error and returns NLAJ_FAIL.
   An empty command list fails */
int nlaJAMMAMakeAcknowledgeIndex(int node, int byte, char *ack, char *com)
{
    NLAJ_ACK_INFO info;
    int funcno;
    int flag;
    int offset;

    if (*com == 0)
        return NLAJ_FAIL;
    info.ackbytes = byte;
    info.ack = (unsigned char *)ack;
    info.com = (unsigned char *)com;
    while (info.ackbytes > 0) {
        funcno = (int)((unsigned char)*(info.com));
        offset = (int)((char *)(info.ack) - (char *)ack);
        nlaJAMMAAcknowledgeIndex[node][funcno] = (char *)NLAJ_ACK_NO_OFFSET;
        flag = (nlaJAMMAAckFunctionTable[funcno])(&info);
        if (flag != 1) {
            nlaJAMMAErrorReport++;
            return NLAJ_FAIL;
        }
        nlaJAMMAAcknowledgeIndex[node][funcno] = (char *)offset;
    }
    return NLAJ_SUCCESS;
}

/* 8C0739E6: nlaJAMMAKeepCommandHead: the node's recent command is the bytes given, then the node's added commands
   (nlaJAMMAAutoCommand, nlaJAMMAAutoCommandBytes) */
void nlaJAMMAKeepCommandHead(int node, int bytes, char *com)
{
    char *dst;
    char *src;
    int i;

    dst = &nlaJAMMARecentAutoCommand[node][0];
    src = com;
    for (i = 0; i < bytes; i++)
        *dst++ = *src++;
    src = &nlaJAMMAAutoCommand[node][0];
    for (i = 0; i < nlaJAMMAAutoCommandBytes[node]; i++)
        *dst++ = *src++;
}

/* 8C073A48: nlaJAMMAAcknowledgeCheckSub: the acknowledge is checked (no answer, the ACK status, the command's status,
   the packet; the node). A good one's report is copied to the node's input buffer and its command indexes are made.
   The errors are counted in the node's information and in the errors' tables. Returns NLAJ_SUCCESS or NLAJ_FAIL */
int nlaJAMMAAcknowledgeCheckSub(int node, NLA_JAMMA_INFO *inf, NLA_JAMMA_ACKNOWLEDGE *ack)
{
    char *src;
    char *dst;
    int i;

    if (ack == 0) {
        inf->AcknowledgeError = 1;
        inf->ReportError = 1;
        nlaJAMMAErrorAcknowledge++;
        return NLAJ_FAIL;
    }
    if ((ack->AckStatus != NLA_JAMMA_ACK_OK) ||
        (ack->Status != NLA_JAMMA_STATUS_OK) ||
        (ack->PacketByte == 0)) {
        inf->AcknowledgeError = 1;
        inf->ReportError = 1;
        nlaJAMMAErrorAcknowledge++;
        if (ack->AckStatus != NLA_JAMMA_ACK_OK)
            nlaJAMMAAcknowError[node][ack->AckStatus]++;
        if (ack->Status != NLA_JAMMA_STATUS_OK)
            nlaJAMMAStatusError[node][ack->Status]++;
        return NLAJ_FAIL;
    }
    if (node != ack->AckNode)
        return NLAJ_FAIL;
    src = &ack->Report;
    dst = &nlaJAMMAInput[node][0];
    for (i = 0; i < ack->PacketByte; i++)
        *dst++ = *src++;
    i = nlaJAMMAMakeAcknowledgeIndex(node, ack->Byte - 2, &nlaJAMMAInput[node][0], &nlaJAMMARecentAutoCommand[node][0]);
    if (i != NLAJ_SUCCESS) {
        inf->ReportError = 1;
        return NLAJ_FAIL;
    }
    return NLAJ_SUCCESS;
}

/* 8C073B28: nlaJAMMAAcknowledgeCheckSub2: the same checks as nlaJAMMAAcknowledgeCheckSub, without the copy: returns
   NLAJ_SUCCESS for an acknowledge of this node */
int nlaJAMMAAcknowledgeCheckSub2(int node, NLA_JAMMA_INFO *inf, NLA_JAMMA_ACKNOWLEDGE *ack)
{
    if (ack == 0) {
        inf->AcknowledgeError = 1;
        inf->ReportError = 1;
        nlaJAMMAErrorAcknowledge++;
        return NLAJ_FAIL;
    }
    if ((ack->AckStatus != NLA_JAMMA_ACK_OK) ||
        (ack->Status != NLA_JAMMA_STATUS_OK) ||
        (ack->PacketByte == 0)) {
        inf->AcknowledgeError = 1;
        inf->ReportError = 1;
        nlaJAMMAErrorAcknowledge++;
        if (ack->AckStatus != NLA_JAMMA_ACK_OK)
            nlaJAMMAAcknowError[node][ack->AckStatus]++;
        if (ack->Status != NLA_JAMMA_STATUS_OK)
            nlaJAMMAStatusError[node][ack->Status]++;
        return NLAJ_FAIL;
    }
    if (node != ack->AckNode)
        return NLAJ_FAIL;
    return NLAJ_SUCCESS;
}

/* 8C073BC4: nlaJAMMACheckCoinCount: the coins of the node's coin report: each chute's count (two bytes), with the
   coin-busy bits counted in the node's CoinError. A count that rose by a coin goes to coinin (the count is kept). A
   count above 4096 (COIN_DEC_LIMIT) gets a decrement command queued for the node. Returns 0 if the node has no coin
   report, else 1 */
int nlaJAMMACheckCoinCount(int node, NLA_JAMMA_INFO *inf, int *coinin)
{
    unsigned char *src;
    int coindata;
    int coinerror;
    int i, j, max;
    char *offset;

    offset = nlaJAMMAAcknowledgeIndex[node][NLA_JAMMA_COMMAND_COIN_READ];
    if ((int)offset == NLAJ_ACK_NO_OFFSET)
        return 0;
    src = (unsigned char *)((int)&nlaJAMMAInput[node][0] + (int)offset);
    if (*src != NLA_JAMMA_REPORT_OK)
        return 0;
    src++;
    max = inf->Coin;
    if (max > NLAC_MAX_SWITCH)
        max = NLAC_MAX_SWITCH;
    for (i = 0; i < max; i++) {
        coindata = ((*(src + 0) << 8) | *(src + 1) << 0);
        coinerror = (coindata & NLAJ_JAMMA_COIN_BUSY);
        src += 2;
        if (coinerror != 0) {
            inf->CoinError |= coinerror;
            continue;
        }
        if (coindata == 0) {
            nlaJAMMACoinFlg[node][i] = 0;
            continue;
        }
        if (coindata > NLC_COIN_DEC_LIMIT) {
            if (nlaJAMMACoinFlg[node][i] == 0) {
                coinin[i] = coindata - nlaJAMMACoinOld[node][i];
                nlaJAMMACoinOld[node][i] = 0;
            }
            j = nlaJAMMAAddCommandBytes[node];
            nlaJAMMAAddCommand[node][j + 0] = NLA_JAMMA_COMMAND_COIN_DECREMENT;
            nlaJAMMAAddCommand[node][j + 1] = i + 1;
            nlaJAMMAAddCommand[node][j + 2] = (coindata >> 8) & 0xff;
            nlaJAMMAAddCommand[node][j + 3] = (coindata >> 0) & 0xff;
            nlaJAMMAAddCommandBytes[node] += 4;
            nlaJAMMACoinFlg[node][i] = 1;
        } else if (nlaJAMMACoinOld[node][i] != coindata) {
            coinin[i] = coindata - nlaJAMMACoinOld[node][i];
            nlaJAMMACoinOld[node][i] = coindata;
        }
    }
    return 1;
}

/* 8C073D18: nlaJAMMACheckServiceButton: the service switches of the node's switch report: bit 6 of each player's
   byte sets NLAC_SW_SERVICE1 << player (up to four). servsw is cleared when the report is there (and left alone
   when it is not) */
void nlaJAMMACheckServiceButton(int node, NLA_JAMMA_INFO *inf, int *servsw)
{
    char *src;
    char *offset;
    int swbytes;
    int i;
    int max;

    offset = nlaJAMMAAcknowledgeIndex[node][NLA_JAMMA_COMMAND_SWITCH_READ];
    src = (char *)((int)&nlaJAMMAInput[node][0] + (int)offset);
    if ((int)offset != NLAJ_ACK_NO_OFFSET) {
        if (*src == NLA_JAMMA_REPORT_OK) {
            *servsw = 0;
            swbytes = inf->Switch[NLA_JAMMA_SWITCH_BYTES];
            max = inf->Switch[NLA_JAMMA_SWITCH_PLAYERS];
            if (max > NLAC_MAX_SWITCH)
                max = NLAC_MAX_SWITCH;
            src += 2;
            for (i = 0; i < max; i++) {
                if ((*src & (1 << _NLAJ_SW_IN_SERVICE)) != 0) {
                    if (i < NLAC_MAX_SWITCH)
                        *servsw |= (NLAC_SW_SERVICE1 << i);
                }
                src += swbytes;
            }
        }
    }
}
