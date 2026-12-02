/* nlc_jamma.h: the NAOMI library's JAMMA I/O access (Sega's nlajamma: the JVS I/O boards read over the Maple bus,
   match/src/nlc_jamma_*.c). The library's state is Sega's (nlajamma.h, the SDK's include: NLA_JAMMA_INFO, the
   acknowledge, the input buffers); the state that the SDK header does not declare is here, at the game's addresses.
   The Maple bus's own routines (the requests and acknowledges, FUN_8c072994 ...) are the library's, beyond these
   files: their names are the game's (Ghidra's), declared where used. */
#ifndef NLC_JAMMA_H
#define NLC_JAMMA_H

#include "sdk.h"
#include <nlam.h>
#include <nlajamma.h>

#define NLC_ADDCMD_MAX  NLA_MAX_JAMMA_AUTO_COMMAND      /* 0x20: the bytes of a node's added commands */

extern int nlaJAMMAAutoCommandBytes[NLA_MAX_JAMMA];                 /* 8C14A58C */
extern char nlaJAMMAAutoCommand[NLA_MAX_JAMMA][NLC_ADDCMD_MAX];     /* 8C14A608 */
extern char nlaJAMMARecentAutoCommand[NLA_MAX_JAMMA][NLC_ADDCMD_MAX * 2];   /* 8C14A9E8 */
extern int nlaJAMMAErrorAcknowledge;                                /* 8C149DC4: the ACK errors counted */
extern int nlaJAMMAErrorReport;                                     /* 8C149DC8: the REPORT errors counted */
extern int nlaJAMMAAcknowError[NLA_MAX_JAMMA][8];                   /* 8C149DCC: by the ACK's status */
extern int nlaJAMMAStatusError[NLA_MAX_JAMMA][8];                   /* 8C14A1AC: by the command's status */
extern int nlaJAMMACoinOld[NLA_MAX_JAMMA][NLAC_MAX_SWITCH];         /* 8C14B1A8 */
extern int nlaJAMMACoinFlg[NLA_MAX_JAMMA][NLAC_MAX_SWITCH];         /* 8C14B398 */
extern int (*nlaJAMMAAckFunctionTable[NLA_MAX_JAMMA_COMMAND])(NLAJ_ACK_INFO *);   /* 8C0DD574 */
extern int nlaSystemBackupUpdateFlag;                               /* 8C14B588 (nlb_vblank.c's) */
extern int nlaJAMMANodes;                                           /* 8C13CA8C */
extern int nlaJAMMAPrimaryNode;                                     /* 8C13CA90 */
extern NLA_JAMMA_INFO nlaJAMMAInfo[NLA_MAX_JAMMA];                  /* 8C13CA94 */

/* 8C073924 */ int nlaJAMMAMakeAcknowledgeIndex(int node, int byte, char *ack, char *com);
/* 8C0739E6 */ void nlaJAMMAKeepCommandHead(int node, int bytes, char *com);
/* 8C073A48 */ int nlaJAMMAAcknowledgeCheckSub(int node, NLA_JAMMA_INFO *inf, NLA_JAMMA_ACKNOWLEDGE *ack);
/* 8C073B28 */ int nlaJAMMAAcknowledgeCheckSub2(int node, NLA_JAMMA_INFO *inf, NLA_JAMMA_ACKNOWLEDGE *ack);
/* 8C073BC4 */ int nlaJAMMACheckCoinCount(int node, NLA_JAMMA_INFO *inf, int *coinin);
/* 8C073D18 */ void nlaJAMMACheckServiceButton(int node, NLA_JAMMA_INFO *inf, int *servsw);

extern char nlaJAMMADoubleCommand[16];                              /* 8C14B58C: the two boards' command (MakeDoubleCommand) */

/* 8C073D90 */ void nlaJAMMARead(int node, int *servsw, int *coinin);
/* 8C073E04 */ int nlaJAMMAMakeDoubleCommand(int node1, int node2);
/* 8C073EBC */ void nlaJAMMAReadDouble(int node1, int *servsw1, int *coinin1, int node2, int *servsw2, int *coinin2);

/* 8C073F6A */ void jammaAccessWait(void);
/* 8C074098 */ int nlaJAMMASearchNodes(void);
/* 8C07416C */ int nlaJAMMAFunctionCheck(int node);
/* 8C0744AC */ void nlaJAMMAInit(void);

#endif
