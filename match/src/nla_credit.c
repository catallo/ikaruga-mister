/* nla_credit.c: the NAOMI library's credit settings and the credit data the game reads: nlaCreditConfForce (sets the
   settings by hand, checks them through the boot ROM service and writes them to the EEPROM), the EEPROM's bytes both
   ways, and nlaGetCreditData (the chutes' credits and the settings, for the game's credit_info). The boot ROM service
   and the EEPROM write are the library's own routines (FUN_8c071150 and up), called here as they are. */
#pragma enumsalwaysint on
#include "sdk.h"
#include "nla_credit.h"

/* 8C0725A0 nla_credit_conf_pack: the settings as the EEPROM keeps them: 11 bytes (MaxCredit, the cabinet and the
   chute type in one, CoinSetting, CreditRate, the two CoinRates, BonusAdd, then the eight sequence counts in pairs) */
void nla_credit_conf_pack(const NLA_CREDIT_CONF *conf, Uint8 *dst)
{
    Sint32 i;

    dst[1] = (Uint8)(conf->CabinetType * 16 + conf->ChuteType);
    dst[0] = (Uint8)conf->MaxCredit;
    dst[2] = (Uint8)conf->CoinSetting;
    dst[3] = (Uint8)conf->CreditRate;
    dst[4] = (Uint8)conf->CoinRate[0];
    dst[5] = (Uint8)conf->CoinRate[1];
    dst[6] = (Uint8)conf->BonusAdd;
    for (i = 0; i < 4; i++)
        dst[7 + i] = (Uint8)(conf->Sequence[i * 2] * 16 + conf->Sequence[i * 2 + 1]);
}

/* 8C0725EE nla_credit_conf_unpack: the settings from the EEPROM's bytes (the inverse of nla_credit_conf_pack); the
   MaxCredit is the table's entry for the DIP setting; the boot ROM service checks them and returns its answer (the
   CoinFlag is not in the bytes and is left as it was) */
int nla_credit_conf_unpack(const Uint8 *src, NLA_CREDIT_CONF *conf, Sint32 dip)
{
    Sint32 seq[8];
    Sint32 i;

    conf->CabinetType = (src[1] >> 4) & 15;
    conf->ChuteType = src[1] & 15;
    conf->MaxCredit = DAT_8c0d7b50[dip];
    conf->CoinSetting = src[2];
    conf->CreditRate = src[3];
    conf->CoinRate[0] = src[4];
    conf->CoinRate[1] = src[5];
    conf->BonusAdd = src[6];
    for (i = 0; i < 4; i++) {
        seq[i * 2] = (src[7 + i] >> 4) & 15;
        seq[i * 2 + 1] = src[7 + i] & 15;
    }
    for (i = 0; i < 8; i++)
        conf->Sequence[i] = seq[i];
    return FUN_8c071150(conf);
}

/* 8C072714 nlaCreditConfForce: sets the credit settings by hand (num 27 takes the rates as given, another number
   takes the rates of that coin setting); the boot ROM service checks them, MaxCredit must be 1 to 999; they are
   written to the EEPROM and the credit service starts again. 0 when they are right, else the bad count (1 for the
   MaxCredit) */
int nlaCreditConfForce(int max, int cabi, int type, int num, int coinrate1, int coinrate2, int bonusadd,
                       int creditrate, int start, int conti)
{
    NLA_CREDIT_CONF *c = &DAT_8c13bd94;
    Uint8 *rate;
    int bad, i;

    c->MaxCredit = max;
    c->CabinetType = cabi;
    c->ChuteType = type;
    c->CoinSetting = num;
    c->Sequence[0] = start;
    c->Sequence[1] = conti;
    for (i = 2; i < 8; i++)
        c->Sequence[i] = 1;
    if (num != 27) {
        rate = FUN_8c071160(num);
        c->CreditRate = rate[0];
        c->CoinRate[0] = rate[1];
        c->CoinRate[1] = rate[2];
        c->BonusAdd = rate[3];
    } else {
        c->CreditRate = creditrate;
        c->CoinRate[0] = coinrate1;
        c->CoinRate[1] = coinrate2;
        c->BonusAdd = bonusadd;
    }
    bad = FUN_8c071150(c);
    if (bad)
        return bad;
    c->MaxCredit = max;
    if ((unsigned)c->MaxCredit > 999 || (unsigned)c->MaxCredit < 1)
        return 1;
    nla_credit_conf_pack(c, DAT_8c13bb34);
    FUN_8c070d8c();
    FUN_8c071170(c, DAT_8c13bdd8, DAT_8c13becc, DAT_8c13beb4);
    FUN_8c07117e(DAT_8c13c9d8);
    return 0;
}

/* 8C073244 nlaGetCreditData: the credit data for the game: each chute's Credit, Remain, BaseRate and Status (four
   bytes each), the settings' CoinFlag, ChuteType, Chute (the cabinet type) and Sequence */
void nlaGetCreditData(NLA_CREDIT_INFO *info)
{
    Uint8 *p = DAT_8c13beb4;
    Sint32 i;

    for (i = 0; i < NLA_CHUTE_MAX; i++, p += 4) {
        info->Player[i].Credit = p[0];
        info->Player[i].Remain = p[1];
        info->Player[i].BaseRate = p[2];
        info->Player[i].Status = p[3];
    }
    info->CoinFlag = DAT_8c13bd94.CoinFlag;
    info->ChuteType = DAT_8c13bd94.ChuteType;
    info->Chute = DAT_8c13bd94.CabinetType;
    for (i = 0; i < NLA_CREDIT_SEQUENCE; i++)
        info->Sequence[i] = DAT_8c13bd94.Sequence[i];
}

/* 8C0732AA nlaGetCreditDataP: the same routine again under another name (the same code, another literal pool) */
void nlaGetCreditDataP(NLA_CREDIT_INFO *info)
{
    Uint8 *p = DAT_8c13beb4;
    Sint32 i;

    for (i = 0; i < NLA_CHUTE_MAX; i++, p += 4) {
        info->Player[i].Credit = p[0];
        info->Player[i].Remain = p[1];
        info->Player[i].BaseRate = p[2];
        info->Player[i].Status = p[3];
    }
    info->CoinFlag = DAT_8c13bd94.CoinFlag;
    info->ChuteType = DAT_8c13bd94.ChuteType;
    info->Chute = DAT_8c13bd94.CabinetType;
    for (i = 0; i < NLA_CREDIT_SEQUENCE; i++)
        info->Sequence[i] = DAT_8c13bd94.Sequence[i];
}
