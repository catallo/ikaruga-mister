/* nlb_credit.c: the NAOMI library's credit service (Sega's nlam credit routines, as the game links them): the next
   credit sound from the queue, a player's sequence (start or continue) and the credits it takes, the check that
   a player has the credits, the old JAMMA coin meters, the credit routine that the coin switches go through, and the
   save of the credits to the backup memory. The boot ROM's service does the arithmetic on the status (FUN_8c0711ae,
   FUN_8c0711bc: the service table); the backup and the SH-4's DMA status are the port's (match/GUIDE.md, the
   hardware notes). */
#pragma enumsalwaysint on
#include "nlb_credit.h"

#define NLB_FREEPLAY 1          /* NLA_FREEPLAY: the coin flag when no coin is taken */
#define NLB_CREDIT_ENOUGH 2     /* NLA_CREDIT_ENOUGH: the status of a player who may start */

/* the boot service's routines (Ghidra's names; the library's table at 8C13BD74) */
void FUN_8c0711ae(NLA_CREDIT_CONF *conf, NlbCreditState *state, NlbCreditStatus *status);
int FUN_8c0711bc(NLA_CREDIT_CONF *conf, NlbCreditState *state, NlbCreditStatus *status, unsigned int coinsw,
                 unsigned int *coinin, NLA_BACKUP_CREDIT *backup);
/* the back-up's counter (+1 unless it is -1; returns the new value) */
int FUN_8c0709e8(unsigned int *counter);
/* the save of the credits to the backup memory, and of the backup memory to the back-up RAM */
void FUN_8c072ef6(void);
void FUN_8c0708ba(void);

NLA_CREDIT_CONF nla_credit_conf;            /* 8C13BD94 */
NlbCreditState nla_credit_state;            /* 8C13BDD8 */
NlbCreditStatus nla_credit_status[4];       /* 8C13BEB4 */
NLA_BACKUP_CREDIT nla_credit_backup;        /* 8C13BECC */

/* 8C073358: nlaGetCreditSound: the next credit sound the service queued (NLA_CREDIT_SOUND: 1 a coin went in, 2 a
   credit went up), or 0 when the queue is empty */
int nlaGetCreditSound(void)
{
    Uint32 n = nla_credit_state.sound_read;

    if (n == nla_credit_state.sound_write)
        return 0;
    nla_credit_state.sound_read = (n + 1) & 15;
    return nla_credit_state.sound[n];
}

/* 8C073384: nlaChangeCreditSequence: a player's sequence (start or continue) is set, and the service works it out */
void nlaChangeCreditSequence(int pl, int sequence)
{
    nla_credit_state.sequence[pl] = sequence;
    FUN_8c0711ae(&nla_credit_conf, &nla_credit_state, nla_credit_status);
}

/* 8C073394: nlaCheckCreditEnough: sets the player's sequence and asks the service whether he has the credits for it.
   If he has, the credits it takes are taken (not in free play; the chute's coins toward the next credit are cleared),
   the sequence is counted in the backup, the credits are saved to the backup memory. Returns 1, or 0 if he has not */
int nlaCheckCreditEnough(int pl, int sequence)
{
    int chute;

    nla_credit_state.sequence[pl] = sequence;
    FUN_8c0711ae(&nla_credit_conf, &nla_credit_state, nla_credit_status);
    if (nla_credit_status[pl].status != NLB_CREDIT_ENOUGH)
        return 0;
    chute = nla_credit_conf.ChuteType == 0 ? 0 : pl;
    if (nla_credit_conf.CoinFlag != NLB_FREEPLAY) {
        if (nla_credit_conf.ChuteType == 0) {
            nla_credit_state.unk_30[1] = 0;
            nla_credit_state.unk_30[0] = 0;
        } else {
            nla_credit_state.unk_30[chute] = 0;
        }
        nla_credit_state.credit[chute] -= nla_credit_conf.Sequence[sequence];
    }
    FUN_8c0711ae(&nla_credit_conf, &nla_credit_state, nla_credit_status);
    FUN_8c0709e8(&nla_credit_backup.SequenceCount[pl][sequence]);
    nla_credit_backup.Credit[chute] = nla_credit_state.credit[chute];
    while (nlb_sb_gdst() != 0)
        ;
    FUN_8c072ef6();
    FUN_8c0708ba();
    return 1;
}

/* 8C0734A4: nlaGetCoinMeterCount: the old JAMMA coin meters' counts (the coin counter's table) */
unsigned int *nlaGetCoinMeterCount(void)
{
    return nla_credit_state.coin_meter;
}

/* 8C0734AA: nlaCreditServiceRoutine: the coin switches (coinsw) and the coins that went in (coinin: one a slot) go to
   the service, which updates the credits and the status; returns what the service returns (the sound count) */
int nlaCreditServiceRoutine(unsigned int coinsw, unsigned int *coinin)
{
    return FUN_8c0711bc(&nla_credit_conf, &nla_credit_state, nla_credit_status, coinsw, coinin, &nla_credit_backup);
}

/* 8C0734F2: nlaUpdateCreditData: the credits are copied to the backup memory and saved to the back-up RAM */
void nlaUpdateCreditData(void)
{
    FUN_8c072ef6();
    FUN_8c0708ba();
}
