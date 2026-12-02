/* nlb_vblank.c: the NAOMI library's per-frame part, which the vertical blank calls (Sega's nlaVblankFunction and the
   routines it runs): the coins that went in on the JAMMA I/O boards are counted, the credit service is given the coins
   and switches each frame, the old JAMMA coin meters are driven, and the credits are written to the back-up RAM
   outside the vertical blank (with the interrupt mask raised meanwhile, sd_a_imask.h). The JVS boards' reads are
   the library's own routines (nlaJAMMARead and nlaJAMMAReadDouble, not yet in this file); the ROM-DMA state and the
   total time's clock are the port's. */
#include "nlb_credit.h"
#include "sd_a_imask.h"

#define NLB_MAX_CHUTE 4         /* NLAC_MAX_SWITCH: the coin chutes */
#define NLB_SW_SERVICE1 0x10    /* NLAC_SW_SERVICE1: the service switch's bit in the switch word */
#define NLB_TOTAL_TIME_MASK 15  /* the total time is written every 16 frames */

/* the library's own routines, in this range or beyond it (Ghidra's names) */
void FUN_8c074a50(int node, int *sw, unsigned int *coin);                 /* nlaJAMMAOldRead: beyond this file */
void FUN_8c073d90(int node, int *sw, unsigned int *coin);                 /* nlaJAMMARead: 8C073D90 */
void FUN_8c073ebc(int node1, int *sw1, unsigned int *coin1, int node2, int *sw2, unsigned int *coin2);
                                                                          /* nlaJAMMAReadDouble: 8C073EBC */
int FUN_8c071562(void);                                                   /* nlaIsRunningROMDMA */
void nlaUpdateTotalTime(void);                                                  /* nlaUpdateTotalTime */

extern int nlaSystemBackupUpdateFlag;   /* 8C14B588: set when the credits changed and must be backed up */

int nlaCoinSwitch1, nlaCoinSwitch2;     /* 8C13CA70, 8C13CA74: the service and coin switches of the first two nodes */
static int nla_coin_count_buffer[NLB_MAX_CHUTE];    /* 8C13CA78: the coins not yet given to the credit service */
static int nla_meter_count[NLB_MAX_CHUTE];          /* 8C13CA60: the old JAMMA meters' count-down (6 to 0 and 12) */
static int nla_vblank_time;                         /* 8C13CA88: the frames counted for the total time */

/* 8C0736C0: nlaOldJAMMACoinCounter: the old JAMMA coin meters, one frame at a time. A meter whose count is above 6
   sets its bit in the output port D and counts down; at 1 to 6 it counts down and clears its coin count; at 0 it
   starts again at 12 if the coin count is not 0. The port's byte is 0 before the bits are set */
void nlaOldJAMMACoinCounter(void)
{
    unsigned int *meter = nlaGetCoinMeterCount();
    int i;

    nlaOutput6149PortD = 0;
    for (i = 0; i < NLB_MAX_CHUTE; i++) {
        if (nla_meter_count[i] > 6) {
            nlaOutput6149PortD |= 1 << i;
            nla_meter_count[i]--;
        } else if (nla_meter_count[i] > 0) {
            nla_meter_count[i]--;
            meter[i] = 0;
        } else if (meter[i] != 0) {
            nla_meter_count[i] = 12;
        }
    }
}

/* 8C073732: nlaVblankFunction: the coins and switches of the I/O boards (one node, two, or the primary node), the
   coins counted for the credit service; then, if the test mode is off, each counted coin becomes one credit's coin
   for the service (nlaCreditServiceRoutine), and the old JAMMA meters run */
void nlaVblankFunction(void)
{
    unsigned int coinin1[NLB_MAX_CHUTE];
    unsigned int coinin2[NLB_MAX_CHUTE];
    int i;

    for (i = 0; i < NLB_MAX_CHUTE; i++) {
        coinin1[i] = 0;
        coinin2[i] = 0;
    }

    if (nlaJAMMANodes == 0) {                   /* no I/O board: the old JAMMA read */
        FUN_8c074a50(0, &nlaCoinSwitch1, coinin1);
        nla_coin_count_buffer[0] += coinin1[0];
    } else if (nlaJAMMANodes == 1) {            /* one I/O board */
        FUN_8c073d90(1, &nlaCoinSwitch1, coinin1);
        nla_coin_count_buffer[0] += coinin1[0];
        nla_coin_count_buffer[1] += coinin1[1];
    } else if (nlaJAMMANodes == 2) {            /* two I/O boards: the second board's first coin counts as the second chute's */
        FUN_8c073ebc(2, &nlaCoinSwitch1, coinin1, 1, &nlaCoinSwitch2, coinin2);
        nlaCoinSwitch1 &= NLB_SW_SERVICE1;
        nlaCoinSwitch2 &= NLB_SW_SERVICE1;
        nlaCoinSwitch1 |= nlaCoinSwitch2 << 1;
        coinin1[1] = coinin2[0];
        coinin1[2] = 0;
        coinin1[3] = 0;
        nla_coin_count_buffer[0] += coinin1[0];
        nla_coin_count_buffer[1] += coinin1[1];
    } else {                                    /* more: the primary node */
        FUN_8c073d90(nlaJAMMAPrimaryNode, &nlaCoinSwitch1, coinin1);
        nla_coin_count_buffer[0] += coinin1[0];
        nla_coin_count_buffer[1] += coinin1[1];
    }

    if (nlaTestMode == 0) {                     /* not in the test mode */
        for (i = 0; i < NLB_MAX_CHUTE; i++) {
            if (nla_coin_count_buffer[i] != 0) {
                coinin1[i] = 1;                 /* one coin at a time for the credit service */
                nla_coin_count_buffer[i]--;
            }
        }
        nlaSystemBackupUpdateFlag += nlaCreditServiceRoutine(nlaCoinSwitch1, coinin1);
        nlaOldJAMMACoinCounter();
    }
}

/* 8C073884: nlaUpdateSystemBackup: outside the vertical blank, the credits are written to the back-up RAM if they changed
   (and no ROM-DMA is running; the interrupt mask is raised while they are written). Every 16 frames the total
   time is written (or the count is held at 15 while a ROM-DMA runs). Not in the test mode */
void nlaUpdateSystemBackup(void)
{
    Uint32 old;

    if (nlaTestMode != 0)
        return;
    if (nlaSystemBackupUpdateFlag != 0) {
        if (FUN_8c071562() == 0) {
            SD_A_IMASK_MAX(old);
            nlaUpdateCreditData();
            nlaSystemBackupUpdateFlag = 0;
            SD_A_IMASK_SET(old);
        }
    }
    nla_vblank_time++;
    if ((nla_vblank_time & NLB_TOTAL_TIME_MASK) == 0) {
        if (FUN_8c071562() == 0)
            nlaUpdateTotalTime();
        else
            nla_vblank_time = NLB_TOTAL_TIME_MASK;
    }
}
