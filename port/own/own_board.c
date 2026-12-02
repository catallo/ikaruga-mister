/* own_board.c: the port's own board (OWNLIB_PLAN.md): the switches, the coins and the credits, in place of the NAOMI
   board library's files (nla_*.c, nlb_*.c, nlc_*.c: 11) and of the boot ROM's credit service, which the host had as a
   transcription of the ROM's code (host/bios.c).

   The arcade's library talks JVS to an I/O board over the Maple bus and hands the coins to a service in the boot ROM.
   The port has no bus, no I/O board and no ROM: its switches are the keyboard, the pads and the MiSTer's inputs, which
   host/jvs.c samples once a frame, with a counter for each coin slot as an I/O board has. This file takes them as they
   are.

   What it has to agree with is what the game looks at:
     - main.c's jvs_read takes the switches and the coin counters out of the library's own tables: the board's last
       report in nlaJAMMAInput[1], each answer found through nlaJAMMAAcknowledgeIndex[1][command] and sized by
       nlaJAMMAInfo[1], with nlaJAMMANodes saying that one board answered. Those tables stay at the arcade's places,
       and every frame's report is written as a board of two players (two switch bytes each) and two coin slots gives
       it: the report byte, the system byte, the players' bytes; the report byte, each slot's counter (high byte
       first). A counter past 4,096 is taken down to nothing at the next read, as the arcade's library asks its board;
     - the main board's own ports (nlaInput6149, its test and service buttons): nothing pressed;
     - the credits: a coin a frame goes to the credit rules below, a service switch held seven frames is a press;
       the game asks for the players' credits (nlaGetCreditData), the coin sounds (nlaGetCreditSound) and whether a
       player may start or continue (nlaCheckCreditEnough), and tells each player's sequence;
     - the system flags (the game reads the sound flag): Japan, sound in the attract, a 31 kHz screen.

   The credit rules are a NAOMI's, by its settings' record (NLA_CREDIT_CONF): the chutes common or one a player, a
   coin's worth by its slot, a bonus coin every so many, so many coins a credit, a most, free play, what a start and a
   continue take. The settings are the board's defaults (one coin a credit, nine at most, one chute for both
   players): the menu that changes them is the boot ROM's, which the port has not. The service switches give a credit
   to every chute, nine in a row at most between coins (the ROM's other way, each player's switch his own, is a setting
   of that menu too).

   The backup memory (32 KB, a file: host/backup.c) keeps what the arcade's keeps, where it keeps it, so the file is
   the one the decompiled library's build reads and writes:
     - the credits and the counts of coins and plays (NLA_BACKUP_CREDIT) in each of two banks, a check word before
       each, so the credits paid for are there at the next start. When neither bank is whole the record starts at
       nothing, and the game's own part is left alone;
     - the game's own part (its settings and rankings: nlaInitUserBackup, nlaUpdateUserBackup): two copies, each
       with a head of its check and size. At the start the game gets the copy that is whole, and is told when neither
       was.
   The check is a 16-bit remainder of the bytes and one more of nothing, by the polynomial 0x1021 from 0xDEBD, 0xEB.
   The board's running time is not counted: nothing shows it. */
#include "sdk.h"
#include <nlam.h>
#include <nlajamma.h>

extern int nlaJAMMANodes;                       /* 8C13CA8C */
extern unsigned char nlaInput6149[16];          /* 8C13BAD8 */

/* host/jvs.c: the switches and each coin slot's counter as last sampled; a counter taken down */
extern void ika_board_read(unsigned char sw[2][2], unsigned *system, unsigned count[2]);
extern void ika_board_coins_down(int slot, unsigned count);

#define BOARD 1                 /* the one I/O board's node */
#define SLOTS 2
#define COUNT_MOST 0x1000

enum { NONE, MORE, ENOUGH };                    /* a player's credits against what his sequence takes */
enum { SOUND_COIN = 1, SOUND_CREDIT = 2 };
#define FREE_PLAY 1                             /* the settings' CoinFlag */

/* ---- the credits ---- */
static NLA_SYSTEM_FLAG flags;
static NLA_CREDIT_CONF conf;
static NLA_BACKUP_CREDIT kept;                  /* the record the backup memory has */
static int kept_new;                            /* it changed: to be written */

static struct {
    unsigned sequence[NLA_CHUTE_MAX];           /* each player's: 0 a start, 1 a continue */
    unsigned credit[NLA_CHUTE_MAX];             /* each chute's credits */
    unsigned part[NLA_CHUTE_MAX];               /* its coins toward the next credit */
    unsigned bonus[NLA_CHUTE_MAX];              /* its coins toward the next bonus coin */
    unsigned down[NLA_CHUTE_MAX];               /* the frames a service switch has been held */
    unsigned switches;                          /* the service switches last frame */
    unsigned presses;                           /* service presses since the last coin */
    unsigned char sound[16];                    /* the coin sounds waiting: a ring */
    unsigned sound_in, sound_out;
} cr;

static int individual(void)
{
    return conf.ChuteType == NLA_CHUTE_INDIVIDUAL;
}

static void sound(int which)
{
    unsigned next = (cr.sound_in + 1) & 15;

    if (next != cr.sound_out) {
        cr.sound[cr.sound_in] = (unsigned char)which;
        cr.sound_in = next;
    }
}

/* a coin of a slot into a chute: the credits it made */
static int coin(int chute, int slot)
{
    int made = 0, b = individual() ? chute : 0;

    cr.presses = 0;
    if (cr.credit[chute] >= conf.MaxCredit || conf.CoinFlag == FREE_PLAY) return 0;
    cr.part[chute] += conf.CoinRate[slot];
    if (conf.BonusAdd != 0) {
        cr.bonus[b] += conf.CoinRate[slot];
        while (cr.bonus[b] >= conf.BonusAdd) {
            cr.bonus[b] -= conf.BonusAdd;
            cr.part[chute]++;
        }
    }
    while (cr.part[chute] >= conf.CreditRate) {
        cr.credit[chute]++;
        made++;
        if (cr.credit[chute] == conf.MaxCredit) {       /* full: what is left over is lost */
            cr.part[chute] = 0;
            cr.bonus[b] = 0;
            break;
        }
        cr.part[chute] -= conf.CreditRate;
    }
    sound(made ? SOUND_CREDIT : SOUND_COIN);
    return made;
}

/* a service credit into a chute: 1 if it took one */
static int service_credit(int chute)
{
    if (cr.credit[chute] >= conf.MaxCredit || conf.CoinFlag == FREE_PLAY) return 0;
    if (++cr.credit[chute] == conf.MaxCredit) cr.part[chute] = 0;
    cr.bonus[chute] = 0;
    sound(SOUND_CREDIT);
    return 1;
}

/* a frame: the service switches (NLAC_SW_SERVICE1 << player) and, for each slot, whether a coin came. 1 when the
   credits or the counts changed */
static int credit_frame(unsigned switches, const unsigned *came)
{
    unsigned before[NLA_CHUTE_MAX], rose = ~cr.switches & switches, press = 0;
    int i, changed = 0, by_coin = 0, by_service = 0, last = individual() ? (int)conf.CabinetType : NLA_CHUTE_MAX - 1;

    for (i = 0; i < NLA_CHUTE_MAX; i++) before[i] = cr.credit[i];
    cr.switches = switches;
    for (i = 0; i < NLA_CHUTE_MAX; i++) {
        unsigned bit = (unsigned)NLAC_SW_SERVICE1 << i;

        if (cr.down[i] == 0) {
            if (rose & bit) cr.down[i] = 1;
        } else if (!(switches & bit)) {
            cr.down[i] = 0;
        } else {
            cr.down[i]++;
        }
        if (cr.down[i] > 6) {
            cr.down[i] = 0;
            press = 1;
        }
    }
    for (i = 0; i <= last; i++)
        if (came[i]) {
            by_coin += individual() ? coin(i, 0) : coin(0, i & 1);
            kept.TotalCoin++;
            kept.CoinChute[i]++;
            changed = 1;
        }
    if (press && cr.presses < 9) {
        changed = 1;
        if (individual()) {
            cr.presses++;
            for (i = 0; i <= last; i++) by_service += service_credit(i);
        } else {
            if (cr.credit[0] < conf.MaxCredit) cr.presses++;
            by_service = service_credit(0);
        }
    }
    kept.ServiceCredit += by_service;
    kept.CoinCredit += by_coin;
    kept.TotalCredit += by_coin + by_service;
    if (changed)
        for (i = 0; i < NLA_CHUTE_MAX; i++) {
            kept.Credit[i] = cr.credit[i];
            kept.CreditAll[i] += cr.credit[i] - before[i];
        }
    return changed;
}

/* a player's chute */
static int chute_of(int pl)
{
    return individual() ? pl : 0;
}

/* what a player has against what his sequence takes */
static int status(int pl)
{
    int c = chute_of(pl);

    if (pl > (int)conf.CabinetType) return NONE;
    if (conf.CoinFlag == FREE_PLAY) return ENOUGH;
    if (cr.credit[c] == 0 && cr.part[c] == 0) return NONE;
    return cr.credit[c] < conf.Sequence[cr.sequence[pl]] ? MORE : ENOUGH;
}

/* ---- the backup memory ---- */
#define BACKUP ((Uint8 *)0xA0200000u)
#define BACKUP_BYTES 0x8000u

/* the check of n bytes */
static Uint32 check(const Uint8 *p, Uint32 n)
{
    Uint32 r = 0xDEBDEB00u, i;
    int k;

    for (i = 0; i <= n; i++) {
        r = (r & 0xFFFFFF00u) + (i < n ? p[i] : 0);
        for (k = 0; k < 8; k++) r = r & 0x80000000u ? r + r + 0x10210000u : r + r;
    }
    return r >> 16;
}

/* the credits' record */
#define BANK_A 0x008            /* a bank: its check word, a word of flags, then 0xF0 bytes, the record first */
#define BANK_B 0x100
#define BANK_BYTES 0xF0

static Uint32 word_at(int at)
{
    Uint32 w;

    memcpy(&w, BACKUP + at, 4);
    return w;
}

static Uint32 bank_check(int bank)
{
    return check(BACKUP + bank + 8, BANK_BYTES);
}

static void bank_write(int bank)
{
    Uint32 check;

    memcpy(BACKUP + bank + 8, &kept, sizeof kept);
    check = bank_check(bank);
    memcpy(BACKUP + bank, &check, 4);
}

static void kept_write(void)
{
    bank_write(BANK_A);
    bank_write(BANK_B);
    kept_new = 0;
}

/* the record of the first bank that is whole, or nothing; both banks are then that */
static void kept_read(void)
{
    int a = (word_at(BANK_A) & 0xFFFF) == bank_check(BANK_A), b = (word_at(BANK_B) & 0xFFFF) == bank_check(BANK_B);

    if (a) memcpy(&kept, BACKUP + BANK_A + 8, sizeof kept);
    else if (b) memcpy(&kept, BACKUP + BANK_B + 8, sizeof kept);
    else memset(&kept, 0, sizeof kept);
    kept_write();
}

/* the game's own part: its bytes in whole words, twice, each copy's head before them */
#define HEAD_A 0x1F8            /* a head: the copy's check, the size, the size in whole words, nothing */
#define HEAD_B 0x208
#define COPIES 0x218            /* the first copy, the second straight after it */

static Uint8 *user;             /* the game's bytes */
static Uint32 user_size, user_room;

static int copy_whole(int head, const Uint8 *copy)
{
    return (word_at(head) & 0xFFFF) == check(copy, user_room);
}

static void user_write(void)
{
    Uint32 head[4];

    head[0] = check(user, user_room);
    head[1] = user_size;
    head[2] = user_room;
    head[3] = 0;
    memcpy(BACKUP + HEAD_A, head, sizeof head);
    memcpy(BACKUP + HEAD_B, head, sizeof head);
    if (user_room != 0) {
        memcpy(BACKUP + COPIES, user, user_room);
        memcpy(BACKUP + COPIES + user_room, user, user_room);
    }
}

/* nlaInitUserBackup (8C0731E8): the game's size bytes are kept from now on, and it gets what the backup memory has
   of them: 0 both copies were whole (the second is given), 1 the first alone, 2 the second alone, 3 neither or of
   another size (nothing but zeros: the game makes its defaults); a copy that was not whole is written again. -1 for
   a size the memory has no room for twice */
int FUN_8c0731e8(int size, void *sdram)
{
    Uint32 room = ((Uint32)size + 3) & ~3u;
    const Uint8 *a = BACKUP + COPIES, *b = a + room;
    int found = 3;

    if (size == 0 || COPIES + room * 2 > BACKUP_BYTES) return -1;
    user = sdram;
    user_size = (Uint32)size;
    user_room = room;
    if (word_at(HEAD_A + 4) == user_size && word_at(HEAD_B + 4) == user_size && word_at(HEAD_A + 8) == room &&
        word_at(HEAD_B + 8) == room)
        found = copy_whole(HEAD_A, a) ? (copy_whole(HEAD_B, b) ? 0 : 1) : (copy_whole(HEAD_B, b) ? 2 : 3);
    if (found == 3) memset(user, 0, room);
    else memcpy(user, found == 1 ? a : b, room);
    if (found != 0) user_write();
    return found;
}

/* nlaUpdateUserBackup (8C073206): the game's bytes as they are now to both copies (before the game has said which
   bytes: the heads of none) */
void FUN_8c073206(void)
{
    user_write();
}

/* ---- the I/O board ---- */
static unsigned coin_seen[SLOTS];       /* each slot's counter as last read */
static int coin_past[SLOTS];            /* it was past COUNT_MOST and has not been seen at nothing since */
static unsigned coin_down[SLOTS];       /* to be taken off it before the next read */
static unsigned coin_wait[SLOTS];       /* coins that came, not yet given to the credits: one goes a frame */

/* the board read: its report where the game looks, the service switches, the coins that came since the last read */
static void board_read(unsigned *service, unsigned *came)
{
    unsigned char sw[2][2];
    unsigned system, count[SLOTS];
    char *report = nlaJAMMAInput[BOARD];
    int i;

    for (i = 0; i < SLOTS; i++)
        if (coin_down[i] != 0) {
            ika_board_coins_down(i, coin_down[i]);
            coin_down[i] = 0;
        }
    ika_board_read(sw, &system, count);
    report[0] = NLA_JAMMA_REPORT_OK;
    report[1] = (char)system;
    report[2] = (char)sw[0][0], report[3] = (char)sw[0][1];
    report[4] = (char)sw[1][0], report[5] = (char)sw[1][1];
    report[6] = NLA_JAMMA_REPORT_OK;
    for (i = 0; i < SLOTS; i++) report[7 + 2 * i] = (char)(count[i] >> 8), report[8 + 2 * i] = (char)count[i];
    *service = 0;
    for (i = 0; i < 2; i++)
        if (sw[i][0] & 1 << _NLAJ_SW_IN_SERVICE) *service |= (unsigned)NLAC_SW_SERVICE1 << i;
    for (i = 0; i < SLOTS; i++) {
        came[i] = 0;
        if (count[i] == 0) {
            coin_past[i] = 0;
        } else if (count[i] > COUNT_MOST) {
            if (!coin_past[i]) {
                came[i] = count[i] - coin_seen[i];
                coin_seen[i] = 0;
            }
            coin_down[i] = count[i];
            coin_past[i] = 1;
        } else if (coin_seen[i] != count[i]) {
            came[i] = count[i] - coin_seen[i];
            coin_seen[i] = count[i];
        }
    }
}

/* ---- what the game calls ---- */
/* the board library's start (8C073070): the flags, the settings, the credits the backup memory has */
void FUN_8c073070(void)
{
    int i;

    memset(&flags, 0, sizeof flags);
    flags.Country = 0;                  /* Japan */
    flags.SoundFlag = 1;                /* sound in the attract */
    flags.MonitorType = 0;              /* (the game turns its own picture) */
    flags.DisplayMode = 1;              /* 31 kHz */
    memset(&conf, 0, sizeof conf);
    conf.MaxCredit = 9;
    conf.CabinetType = NLA_CHUTE_2;     /* two players */
    conf.ChuteType = NLA_CHUTE_COMMON;
    for (i = 0; i < NLA_CREDIT_SEQUENCE; i++) conf.Sequence[i] = 1;
    conf.CoinRate[0] = conf.CoinRate[1] = 1;
    conf.CreditRate = 1;
    memset(&cr, 0, sizeof cr);
    kept_read();
    for (i = 0; i < NLA_CHUTE_MAX; i++) cr.credit[i] = kept.Credit[i];
}

/* the I/O boards found (nlaJAMMAInit, 8C0744AC): one, of two players with thirteen switches each and two coin slots;
   its counters as they stand are no coins; its first report */
void FUN_8c0744ac(void)
{
    static const char name[] = "the port's switches";
    NLA_JAMMA_INFO *board = &nlaJAMMAInfo[BOARD];
    unsigned char sw[2][2];
    unsigned system, service, came[SLOTS];
    int i, j;

    for (i = 0; i < NLA_MAX_JAMMA; i++) {
        memset(&nlaJAMMAInfo[i], 0, sizeof nlaJAMMAInfo[i]);
        nlaJAMMAInfo[i].node = i;
        memset(nlaJAMMAInput[i], 0, sizeof nlaJAMMAInput[i]);
        for (j = 0; j < NLA_MAX_JAMMA_COMMAND; j++) nlaJAMMAAcknowledgeIndex[i][j] = (char *)NLAJ_ACK_NO_OFFSET;
    }
    memset(nlaInput6149, 0xFF, 16);
    memcpy(board->IDCode, name, sizeof name);
    board->Switch[NLA_JAMMA_SWITCH_PLAYERS] = 2;
    board->Switch[NLA_JAMMA_SWITCH_SWITCHES] = 13;
    board->Switch[NLA_JAMMA_SWITCH_BYTES] = 2;
    board->Coin = SLOTS;
    nlaJAMMAAcknowledgeIndex[BOARD][NLA_JAMMA_COMMAND_SWITCH_READ] = (char *)0;
    nlaJAMMAAcknowledgeIndex[BOARD][NLA_JAMMA_COMMAND_COIN_READ] = (char *)6;
    nlaJAMMANodes = 1;
    ika_board_read(sw, &system, coin_seen);
    for (i = 0; i < SLOTS; i++) coin_past[i] = 1, coin_down[i] = 0, coin_wait[i] = 0;
    board_read(&service, came);
}

/* each frame (nlaVblankFunction, 8C073732): the board read, a coin of each slot to the credits */
void FUN_8c073732(void)
{
    unsigned service, came[NLA_CHUTE_MAX];
    int i;

    for (i = 0; i < NLA_CHUTE_MAX; i++) came[i] = 0;
    board_read(&service, came);
    for (i = 0; i < SLOTS; i++) {
        coin_wait[i] += came[i];
        came[i] = 0;
        if (coin_wait[i] != 0) {
            came[i] = 1;
            coin_wait[i]--;
        }
    }
    kept_new |= credit_frame(service, came);
}

/* 1 when the board's bus is idle (8C0716BE): the port's has nothing on it */
Sint32 FUN_8c0716be(void)
{
    return 1;
}

/* each frame (nlaUpdateSystemBackup, 8C073884): the credits' record to the backup memory when it changed */
void FUN_8c073884(void)
{
    if (kept_new) kept_write();
}

/* nlaGetSystemFlag (8C07284E) */
NLA_SYSTEM_FLAG *FUN_8c07284e(void)
{
    return &flags;
}

/* the settings, for whatever sets them (port/tools/own_board_check.c plays through them all) */
NLA_CREDIT_CONF *own_board_conf(void)
{
    return &conf;
}

/* nlaGetCreditData (8C073244): each player's credits, coins toward the next and how many make one (the common
   chute's are the first player's alone), his status, and the settings the game shows by */
void FUN_8c073244(NLA_CREDIT_INFO *info)
{
    int i;

    for (i = 0; i < NLA_CHUTE_MAX; i++) {
        int has = i <= (int)conf.CabinetType && (individual() || i == 0);

        info->Player[i].Credit = has ? cr.credit[i] & 0xFF : 0;
        info->Player[i].Remain = has ? cr.part[i] & 0xFF : 0;
        info->Player[i].BaseRate = has ? conf.CreditRate & 0xFF : 0;
        info->Player[i].Status = status(i);
    }
    info->CoinFlag = conf.CoinFlag;
    info->ChuteType = conf.ChuteType;
    info->Chute = conf.CabinetType;
    for (i = 0; i < NLA_CREDIT_SEQUENCE; i++) info->Sequence[i] = conf.Sequence[i];
}

/* nlaGetCreditSound (8C073358): the next coin sound waiting (1 a coin, 2 a credit), 0 none */
int FUN_8c073358(void)
{
    int which;

    if (cr.sound_out == cr.sound_in) return 0;
    which = cr.sound[cr.sound_out];
    cr.sound_out = (cr.sound_out + 1) & 15;
    return which;
}

/* nlaChangeCreditSequence (8C073384): a player is at a start (0) or a continue (1) */
void FUN_8c073384(int pl, int sequence)
{
    cr.sequence[pl] = sequence;
}

/* nlaCheckCreditEnough (8C073394): if the player has the credits his sequence takes they are taken (none in free
   play), with his chute's coins toward a bonus, the play is counted and the record written: 1, else 0 */
int FUN_8c073394(int pl, int sequence)
{
    int c = chute_of(pl);

    cr.sequence[pl] = sequence;
    if (status(pl) != ENOUGH) return 0;
    if (conf.CoinFlag != FREE_PLAY) {
        if (individual()) cr.bonus[c] = 0;
        else cr.bonus[0] = cr.bonus[1] = 0;
        cr.credit[c] -= conf.Sequence[sequence];
    }
    if (kept.SequenceCount[pl][sequence] != 0xFFFFFFFFu) kept.SequenceCount[pl][sequence]++;
    kept.Credit[c] = cr.credit[c];
    kept_write();
    return 1;
}
