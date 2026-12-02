/* nla_credit.h: the NAOMI library's credit service (match/src/nla_credit.c): the credit settings (NLA_CREDIT_CONF,
   kept by nlaCreditConfForce and in the EEPROM), the credit data the game reads (nlaGetCreditData), and the library
   routines they call (FUN_8c071150 and up: the boot ROM service table, which is not in this file) */
#ifndef NLA_CREDIT_H
#define NLA_CREDIT_H

#include "sdk.h"

extern NLA_CREDIT_CONF DAT_8c13bd94;    /* the credit settings: MaxCredit, CabinetType, ChuteType, CoinFlag, CoinSetting,
                                           Sequence[8], CoinRate[2], BonusAdd, CreditRate */
extern Uint8 DAT_8c13beb4[16];          /* the credit state of the four chutes: Credit, Remain, BaseRate, Status (bytes) */
extern Uint8 DAT_8c13bdd8[];            /* the credit service's state (its own record, the library's) */
extern Sint32 DAT_8c13becc[56];         /* the credit backup record (NLA_BACKUP_CREDIT: 56 words); nla_jvs copies it */
extern Uint8 *DAT_8c13bb34;             /* the EEPROM's credit bytes (11 of them), written by nlaCreditConfForce */
extern Sint32 DAT_8c13c9d8;             /* the shared-memory use the service mode change takes */
extern Sint32 DAT_8c0d7b50[8];          /* ROM: the MaxCredit for each DIP setting */

/* the boot ROM service table's entries (the library's own routines, called through its table) */
int FUN_8c071150(NLA_CREDIT_CONF *conf);                            /* nlaBootCall4: check the settings */
Uint8 *FUN_8c071160(Sint32 setting);                                /* nlaBootCall5: the rates of a coin setting */
void FUN_8c071170(NLA_CREDIT_CONF *conf, void *state, void *backup, void *status);  /* nlaInitCreditData */
int FUN_8c07117e(Sint32 shared);                                    /* nlaCredirServiceModeChange */
void FUN_8c070d8c(void);                                            /* writes the EEPROM's credit bytes */

void nla_credit_conf_pack(const NLA_CREDIT_CONF *conf, Uint8 *dst);
int nla_credit_conf_unpack(const Uint8 *src, NLA_CREDIT_CONF *conf, Sint32 dip);
int nlaCreditConfForce(int max, int cabi, int type, int num, int coinrate1, int coinrate2, int bonusadd,
                       int creditrate, int start, int conti);
void nlaGetCreditData(NLA_CREDIT_INFO *info);
void nlaGetCreditDataP(NLA_CREDIT_INFO *info);

#endif
