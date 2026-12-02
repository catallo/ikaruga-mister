/* nlc_jamma_read.c: the NAOMI library's JAMMA reads (Sega's nlajamma.c, the NAOMI version): one I/O board read
   (nlaJAMMARead: its added commands sent with the request, the acknowledge checked, the coins and the service switch
   taken from its report), the two boards' commands put together in one request (nlaJAMMAMakeDoubleCommand), and the
   two boards read in that one request (nlaJAMMAReadDouble). The request's own routines are the library's (the Maple
   bus: nlaJAMMAAcknowledge2 and nlaJAMMAAcknowledge2Double send and receive it, the library's names) and are not in this file. */
#include "nlc_jamma.h"

/* the Maple request's acknowledge: the library's (Ghidra's names; they touch the Maple bus) */
NLA_JAMMA_ACKNOWLEDGE *nlaJAMMAAcknowledge2(int id, int node, int bytes, char *com);        
NLA_JAMMA_ACKNOWLEDGE *nlaJAMMAAcknowledge2Double(int id, int nodes, int bytes, char *com);

/* 8C073D90: nlaJAMMARead: the node's added commands are sent with the request, the acknowledge is checked and the
   report's coins and service switch are taken. The added commands are then cleared */
void nlaJAMMARead(int node, int *servsw, int *coinin)
{
    NLA_JAMMA_ACKNOWLEDGE *ack;
    NLA_JAMMA_INFO *inf;
    int flag;

    nlaJAMMAKeepCommandHead(node, nlaJAMMAAddCommandBytes[node], &nlaJAMMAAddCommand[node][0]);
    ack = nlaJAMMAAcknowledge2(0, node, nlaJAMMAAddCommandBytes[node], &nlaJAMMAAddCommand[node][0]);
    nlaJAMMAAddCommandBytes[node] = 0;
    inf = &nlaJAMMAInfo[node];
    flag = nlaJAMMAAcknowledgeCheckSub(node, inf, ack);
    if (flag == NLAJ_FAIL)
        return;
    nlaJAMMACheckCoinCount(node, inf, coinin);
    nlaJAMMACheckServiceButton(node, inf, servsw);
}

/* 8C073E04: nlaJAMMAMakeDoubleCommand: the first board's request (its added commands, which are also its recent
   command) and then the second's, one after the other in nlaJAMMADoubleCommand: each as its node number, its byte
   count and its bytes. Returns the length of the request */
int nlaJAMMAMakeDoubleCommand(int node1, int node2)
{
    char *dst;
    int i;

    dst = &nlaJAMMADoubleCommand[0];

    nlaJAMMAKeepCommandHead(node1, nlaJAMMAAddCommandBytes[node1], &nlaJAMMAAddCommand[node1][0]);
    *dst++ = node1;
    *dst++ = nlaJAMMAAddCommandBytes[node1];
    for (i = 0; i < nlaJAMMAAddCommandBytes[node1]; i++)
        *dst++ = nlaJAMMAAddCommand[node1][i];

    nlaJAMMAKeepCommandHead(node2, nlaJAMMAAddCommandBytes[node2], &nlaJAMMAAddCommand[node2][0]);
    *dst++ = node2;
    *dst++ = nlaJAMMAAddCommandBytes[node2];
    for (i = 0; i < nlaJAMMAAddCommandBytes[node2]; i++)
        *dst++ = nlaJAMMAAddCommand[node2][i];

    return (int)(dst - nlaJAMMADoubleCommand);
}

/* 8C073EBC: nlaJAMMAReadDouble: the two boards read in one request. The first board's acknowledge is checked and its
   coins and service switch taken; then the second's, which follows the first's report (its packet and 3 bytes on).
   Nothing is taken from a board whose acknowledge is bad, and the second is not read then */
void nlaJAMMAReadDouble(int node1, int *servsw1, int *coinin1, int node2, int *servsw2, int *coinin2)
{
    NLA_JAMMA_ACKNOWLEDGE *ack;
    NLA_JAMMA_INFO *inf;
    int flag;
    int bytes;

    bytes = nlaJAMMAMakeDoubleCommand(node1, node2);
    ack = nlaJAMMAAcknowledge2Double(0, 2, bytes, nlaJAMMADoubleCommand);
    nlaJAMMAAddCommandBytes[node1] = 0;
    nlaJAMMAAddCommandBytes[node2] = 0;
    inf = &nlaJAMMAInfo[node1];
    flag = nlaJAMMAAcknowledgeCheckSub(node1, inf, ack);
    if (flag == NLAJ_FAIL)
        return;
    nlaJAMMACheckCoinCount(node1, inf, coinin1);
    nlaJAMMACheckServiceButton(node1, inf, servsw1);
    ack = (NLA_JAMMA_ACKNOWLEDGE *)((char *)ack + ack->PacketByte + 3);
    inf = &nlaJAMMAInfo[node2];
    flag = nlaJAMMAAcknowledgeCheckSub(node2, inf, ack);
    if (flag == NLAJ_FAIL)
        return;
    nlaJAMMACheckCoinCount(node2, inf, coinin2);
    nlaJAMMACheckServiceButton(node2, inf, servsw2);
}
