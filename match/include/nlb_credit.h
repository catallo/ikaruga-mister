/* nlb_credit.h: the NAOMI library's credit service as the game's copy of it keeps it (match/src/nlb_credit.c): the
   coin settings (NLA_CREDIT_CONF, nlam.h), the credit state the boot service works on, the players' status bytes,
   the coin sound queue and the credits' backup (NLA_BACKUP_CREDIT, nlam.h). Their addresses are the game's. */
#ifndef NLB_CREDIT_H
#define NLB_CREDIT_H

#include "sdk.h"
#include <nlam.h>

/* the credit service's own state (8C13BDD8, 0xDC bytes): the layout of the library's CREDIT_STATE */
typedef struct NlbCreditState {
    Uint32 sequence[4];         /* +0x00: each player's sequence (NLA_SEQUENCE_START or _CONTINUE) */
    Uint32 credit[4];           /* +0x10: each chute's credits */
    Uint32 unk_20[4];           /* +0x20 */
    Uint32 unk_30[4];           /* +0x30: the coins toward the next credit; cleared when a credit is taken */
    Uint32 unk_40[9];           /* +0x40 */
    unsigned int coin_meter[4];   /* +0x64: the old JAMMA coin meters (nlaGetCoinMeterCount) */
    Uint32 sound[16];           /* +0x74: the credit sounds queued (NLA_CREDIT_SOUND), a ring of 16 */
    Uint32 sound_write;         /* +0xB4: the ring's write index */
    Uint32 sound_read;          /* +0xB8: the ring's read index */
    Uint32 unk_bc[8];           /* +0xBC */
} NlbCreditState;

/* a player's status as the boot service writes it (8C13BEB4, four of these): status 2 is NLA_CREDIT_ENOUGH */
typedef struct NlbCreditStatus {
    Uint8 credit;               /* +0 */
    Uint8 remain;               /* +1 */
    Uint8 base_rate;            /* +2 */
    Uint8 status;               /* +3: NLA_CREDIT_ZERO, _MORE or _ENOUGH */
} NlbCreditStatus;

extern NLA_CREDIT_CONF nla_credit_conf;        /* 8C13BD94: the coin settings (credit_conf points here) */
extern NlbCreditState nla_credit_state;        /* 8C13BDD8: the credit state */
extern NlbCreditStatus nla_credit_status[4];   /* 8C13BEB4: the players' status */
extern NLA_BACKUP_CREDIT nla_credit_backup;    /* 8C13BECC: the credits kept for the backup memory */

int nlaGetCreditSound(void);                                 /* 8C073358 */
void nlaChangeCreditSequence(int pl, int sequence);          /* 8C073384 */
int nlaCheckCreditEnough(int pl, int sequence);              /* 8C073394 */
unsigned int *nlaGetCoinMeterCount(void);                    /* 8C0734A4 */
int nlaCreditServiceRoutine(unsigned int coinsw, unsigned int *coinin);   /* 8C0734AA */
void nlaUpdateCreditData(void);                              /* 8C0734F2 */

/* the G2 system block's GD-ROM DMA status register (0xA05F7418): 0 when no DMA is running. The port provides it */
Uint32 nlb_sb_gdst(void);

#endif
