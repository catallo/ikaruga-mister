/* bios.c: the NAOMI board's boot ROM services and the board's hardware that the library reads, natively.
   Sega's NAOMI library (match/src nla_*.c, nlb_*.c) calls the boot ROM through a table of code pointers (DAT_8c13bd74,
   set by FUN_8c0710fc to 0xAC018000, where the BIOS leaves its service code, copied from its ROM at 0x60000): the
   credit settings' check and rates, the credit state's start, the credit service (coins and service switches to
   credits, the coin sound queue), the status of each player, the BIOS's own copy of the system flags and credit
   settings (0x0C01F100, 0x0C01F000). The BIOS is SH-4 code; these are its routines, transcribed (its Ghidra
   decompilation, 21578e's 0x0C018xxx) to C, working on the library's own records in the game's RAM:
     table +0x10 0C018436 conf check      +0x14 0C018422 a coin setting's rates   +0x18 0C01862C credit state start
     +0x20 0C01874E players' status       +0x24 0C018E08 the credit service      +0x28 0C0183A4, +0x2C 0C0183BC defaults
   and the library's own set-up of the system (FUN_8c073070 and FUN_8c072f60, undecompiled so far; the EEPROM and the
   backup's round trip are left out: the settings are the BIOS's defaults, the credits start at 0).
   Hardware here: the G2/system bus registers at 0xA05F7418 (GD-ROM DMA status: idle) and 0xA05F700C, the board's ROM
   area at 0xA01FFD00 (what the board check compares), the SRAM (backup.c) and the BIOS's RAM words. */
#define _GNU_SOURCE
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include "host.h"

#ifndef MAP_FIXED_NOREPLACE
#define MAP_FIXED_NOREPLACE 0x100000
#endif
#define W(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define B(a) (*(volatile uint8_t *)(uintptr_t)(a))

#define BIOS_TABLE  0x8C018000u         /* the table at 0xAC018000 as the game's RAM has it */
#define BIOS_CONF   0x8C01F000u         /* the BIOS's credit settings (0x44 bytes) */
#define BIOS_FLAGS  0x8C01F100u         /* the BIOS's system flags (0x14 bytes) */
#define BIOS_F130   0x8C01F130u
#define V_SVCTABLE  0x8C13BD74u         /* DAT_8c13bd74: the table's address */
#define V_RELEASE   0x8C13BD78u         /* DAT_8c13bd78: the release boot ROM flag */
#define V_DIP       0x8C13BD7Cu         /* the DIP switches */
#define V_FLAGS     0x8C13BD80u         /* NLA_SYSTEM_FLAG */
#define V_CONF      0x8C13BD94u         /* NLA_CREDIT_CONF */
#define V_STATE     0x8C13BDD8u         /* the credit service's state */
#define V_STATUS    0x8C13BEB4u         /* the players' status */
#define V_BACKUP    0x8C13BECCu         /* NLA_BACKUP_CREDIT */
#define V_TESTMODE  0x8C13BACCu
#define V_INPUT6149 0x8C13BAD8u
#define V_C9D8      0x8C13C9D8u
#define V_CA5C      0x8C13CA5Cu
#define V_MAXTABLE  0x8C0D7B50u         /* the game's copy of the BIOS's MaxCredit by country */
#define V_BOARDREF  0x8C0DCEF5u         /* the 0x70 bytes the board check compares with the board's ROM area */
#define SB_GDST     0xA05F7418u
#define SB_700C     0xA05F700Cu
#define BOARD_ROM   0xA01FFD00u

typedef uint32_t u32;

#ifdef IKA_OWN
/* the port's own board (own/own_board.c) has the credits by its own rules and no board check: nothing of the boot ROM
   is here, and its places in memory are not needed */
int ika_board_map(void) { return 0; }
void ika_bios_init(void) {}
#else
/* ---- the hardware ---- */
/* nlb_sb_gdst: the GD-ROM DMA's status, which nlb_credit.c's wait reads (an accessor: the register is the port's) */
u32 nlb_sb_gdst(void) { return W(SB_GDST); }

/* FUN_8c0716be (the NAOMI library: 1 when the Maple bus is idle, and then the bus's flag word set to 0xC000) */
int FUN_8c0716be(void)
{
    if (W(SB_GDST) == 0) { W(SB_700C) = 0xC000; return 1; }
    return 0;
}
/* FUN_8c071562 (nlaIsRunningROMDMA: 0 when no DMA runs and the flag word has its 0x4000 bit) */
int FUN_8c071562(void)
{
    return (W(SB_GDST) == 0 && (W(SB_700C) & 0x4000) != 0) ? 0 : 1;
}

/* the board's ROM area: 0x70 bytes at 0xA01FFD00 that are the program's table, each less its index modulo 8 */
static void board_rom_fill(void)
{
    int i;
    for (i = 0; i < 0x70; i++) B(BOARD_ROM + i) = (uint8_t)((int8_t)B(V_BOARDREF + i) - (i & 7));
}
/* FUN_8c072854: the board check: 1 (a release boot ROM) when the area matches */
void FUN_8c072854(void)
{
    int i, ok = 1;
    for (i = 0; i < 0x70; i++)
        if ((int)(int8_t)B(V_BOARDREF + i) - (i & 7) != (int)(int8_t)B(BOARD_ROM + i)) { ok = 0; break; }
    W(V_RELEASE) = (u32)ok;
}

int ika_board_map(void)
{
    void *p = mmap((void *)0xA01FF000u, 0x1000, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    if (p != (void *)0xA01FF000u) { fprintf(stderr, "ika: board ROM area: %s\n", strerror(errno)); return -1; }
    return 0;
}

/* ---- the boot ROM's services ---- */
static const uint8_t rates[29][4] = {   /* 0C018304: credit rate, coin rates 1 and 2, bonus, by coin setting */
    {1,1,1,0}, {1,2,1,0}, {1,3,1,0}, {1,4,1,0}, {1,5,1,0}, {1,2,2,0}, {1,5,2,0}, {1,3,3,0}, {1,4,4,0}, {1,5,5,0},
    {1,6,6,0}, {2,1,1,0}, {2,2,1,0}, {2,4,1,0}, {1,1,1,2}, {1,2,1,2}, {3,1,1,0}, {4,1,1,0}, {1,1,1,4}, {1,4,1,4},
    {5,1,1,0}, {3,5,1,5}, {2,1,1,5}, {2,5,1,5}, {1,1,1,5}, {1,5,1,5}, {1,1,1,0}, {1,1,1,0}, {6,211,11,0} };
static u32 service_flag;                /* 0C019DAC: the credit service's mode (set at the state's start) */
static u32 held_count[4];               /* 0C019DB0: the service switches' counts in the individual mode */

/* +0x14: the rates of a coin setting (above 0x1C: setting 0) */
static const uint8_t *bios_rates(int n) { return rates[n > 0x1C || n < 0 ? 0 : n]; }

/* +0x10: the settings checked: the bits of what is wrong; all put back to the defaults if any is */
static u32 bios_conf_check(u32 *c)
{
    u32 bad = c[4] > 0x1B, *p;
    int i;
    c[3] = 0;
    if (c[4] == 0x1A) c[3] = 1;
    if (W(BIOS_FLAGS) < 8) c[0] = W(V_MAXTABLE + W(BIOS_FLAGS) * 4);
    if (c[0] < 9 || c[0] > 0x18) bad |= 2;
    if ((int)c[1] > 3) bad |= 4;
    if ((int)c[2] > 1) bad |= 8;
    if ((int)c[3] > 1) bad |= 0x10;
    if (c[13] == 0 || c[13] > 9) bad |= 0x20;
    if (c[14] == 0 || c[14] > 9) bad |= 0x40;
    if (c[15] > 9) bad |= 0x80;
    if (c[16] == 0 || c[16] > 9) bad |= 0x100;
    for (p = c + 5, i = 9; p < c + 13; p++, i++)
        if (*p == 0 || *p > 5) bad |= 1u << i;
    if (bad) {
        c[0] = 9; c[1] = 1; c[2] = 0; c[3] = 0; c[4] = 0;
        c[16] = 1; c[13] = 1; c[14] = 1; c[15] = 0;
        for (p = c + 5; p < c + 13; p++) *p = 1;
    }
    return bad;
}

/* +0x18: the credit state started: the credits from the backup, everything else 0; the status area's four bytes after it */
static u32 bios_state_init(u32 *c, u32 *s, u32 *backup, uint8_t *status)
{
    int i;
    service_flag = W(0xA0200104) == 1 && W(0xA020000C) == 1;
    s[0x50 / 4] = 0; s[0xb4 / 4] = 0; s[0xb8 / 4] = 0;
    s[0xcc / 4] = s[0xd0 / 4] = s[0xd4 / 4] = s[0xd8 / 4] = 0;
    for (i = 0; i < 4; i++) {
        s[0x10 / 4 + i] = backup[i];
        s[i] = 0; s[0x20 / 4 + i] = 0; s[0x30 / 4 + i] = 0;
        s[0x40 / 4 + i] = 0; s[0x64 / 4 + i] = 0; s[0x54 / 4 + i] = 0; s[0xbc / 4 + i] = 0;
        held_count[i] = 0;
    }
    status[0x10] = (uint8_t)c[1];
    if (c[2] != 0) status[0x10] |= 0x80;
    status[0x11] = (uint8_t)c[3];
    status[0x12] = 2;
    status[0x13] = 1;
    return 0;
}

/* +0x20: each player's status bytes (credit, remain, base rate, 0 none / 1 more / 2 enough to start) */
static void bios_status(u32 *c, u32 *s, uint8_t *out)
{
    int cab = (int)c[1], i;
    if (c[2] == 1) {
        for (i = 0; i <= cab; i++, out += 4) {
            u32 cr = s[0x10 / 4 + i] & 0xff, re = s[0x20 / 4 + i] & 0xff;
            out[0] = (uint8_t)cr; out[1] = (uint8_t)re; out[2] = (uint8_t)c[16];
            if (c[3] == 1) out[3] = 2;
            else if (cr == 0 && re == 0) out[3] = 0;
            else out[3] = cr < c[5 + s[i]] ? 1 : 2;
        }
    } else {
        u32 cr = s[0x10 / 4] & 0xff, re = s[0x20 / 4] & 0xff;
        out[0] = (uint8_t)cr; out[1] = (uint8_t)re; out[2] = (uint8_t)c[16];
        for (i = 0; i <= cab; i++, out += 4) {
            if (c[3] == 1) out[3] = 2;
            else if (cr == 0 && re == 0) out[3] = 0;
            else out[3] = c[5 + s[i]] <= cr ? 2 : 1;
        }
    }
}

static void sound_put(u32 *s, u32 v)    /* 0C018846: the coin sounds' ring (16): +0xB4 written, +0xB8 read */
{
    u32 n = (s[0xb4 / 4] + 1) & 0xf;
    if (n != s[0xb8 / 4]) { s[0x74 / 4 + s[0xb4 / 4]] = v; s[0xb4 / 4] = n; }
}

/* 0C01886E: coins of one slot (the coin rate of slot `slot`) into a chute's credits: the number of credits it made */
static int coin_add(u32 *c, u32 *s, int chute, int slot)
{
    int made = 0, pc = c[2] == 0 ? 0 : chute;
    s[0x50 / 4] = 0;
    if (s[0x10 / 4 + chute] < c[0] && c[3] != 1) {
        s[0x20 / 4 + chute] += c[13 + slot];
        if (c[15] != 0) {
            s[0x30 / 4 + pc] += c[13 + slot];
            while (s[0x30 / 4 + pc] >= c[15]) { s[0x30 / 4 + pc] -= c[15]; s[0x20 / 4 + chute]++; }
        }
        while (s[0x20 / 4 + chute] >= c[16]) {
            s[0x10 / 4 + chute]++;
            made++;
            if (s[0x10 / 4 + chute] == c[0]) { s[0x20 / 4 + chute] = 0; s[0x30 / 4 + pc] = 0; break; }
            s[0x20 / 4 + chute] -= c[16];
        }
        sound_put(s, made == 0 ? 1 : 2);
    }
    if (c[2] == 0) {
        if (c[13] == c[14]) s[0x64 / 4]++; else s[0x64 / 4 + slot]++;
    } else s[0x64 / 4]++;
    return made;
}

/* a service credit to a chute (the service switch held): 1 if it made one */
static int svc_credit(u32 *c, u32 *s, int chute)
{
    if (s[0x10 / 4 + chute] < c[0] && c[3] != 1) {
        if (++s[0x10 / 4 + chute] == c[0]) s[0x20 / 4 + chute] = 0;
        s[0x30 / 4 + chute] = 0;
        sound_put(s, 2);
        return 1;
    }
    return 0;
}

/* 0C0189D0: the common chute: every coin is the one chute's; returns the conf's address (the BIOS's r0 there) or 1 */
static uintptr_t service_common(u32 *c, u32 *s, u32 held, u32 *bk)
{
    uintptr_t ret = (uintptr_t)c;
    int i, coins = 0, svc = 0;
    for (i = 0; i < 4; i++)
        if (s[0x40 / 4 + i]) {
            s[0x40 / 4 + i]--;
            coins += coin_add(c, s, 0, i & 1);
            ret = 1;
            bk[12]++; bk[8 + i]++;
        }
    if (held != 0 && s[0x50 / 4] < 9) {
        if (s[0x10 / 4] < c[0]) s[0x50 / 4]++;
        if (s[0x10 / 4] < c[0] && c[3] != 1) {
            if (++s[0x10 / 4] == c[0]) s[0x20 / 4] = 0;
            s[0x30 / 4] = 0;
            svc = 1;
            sound_put(s, 2);
        }
        ret = 1;
    }
    bk[14] += svc; bk[13] += coins; bk[15] += coins + svc;
    return ret;
}

/* 0C018BC0: a chute each (the individual mode) */
static int service_individual(u32 *c, u32 *s, u32 held, u32 *bk)
{
    int coins = 0, svc = 0, any = 0, i, cab = (int)c[1];
    for (i = 0; i <= cab; i++)
        if (s[0x40 / 4 + i]) {
            s[0x40 / 4 + i]--;
            coins += coin_add(c, s, i, 0);
            bk[12]++; bk[8 + i]++;
            any = 1;
        }
    if (held != 0) {
        if (service_flag == 0) {
            if (s[0x50 / 4] < 9) {
                any = 1;
                s[0x50 / 4]++;
                for (i = 0; i <= cab; i++) svc += svc_credit(c, s, i);
            }
        } else {
            for (i = 0; i <= cab; i++)
                if ((held >> i & 1) && held_count[i] < 9) {
                    held_count[i]++;
                    any = 1;
                    svc += svc_credit(c, s, i);
                }
        }
    }
    bk[14] += svc; bk[13] += coins; bk[15] += coins + svc;
    return any;
}

/* +0x24: the credit service, once a frame: coinsw the service switches (0x10 << chute), coinin each chute's new coins */
static uintptr_t bios_service(u32 *c, u32 *s, uint8_t *status, u32 coinsw, const u32 *coinin, u32 *bk)
{
    u32 old[4], held = 0, bit, old_sw;
    uintptr_t ret;
    int i;
    for (i = 0; i < 4; i++) old[i] = s[0x10 / 4 + i];
    old_sw = s[0xcc / 4];
    s[0xd0 / 4] = old_sw;
    s[0xcc / 4] = coinsw;
    s[0xd4 / 4] = ~old_sw & coinsw;
    s[0xd8 / 4] = ~coinsw & old_sw;
    for (i = 0, bit = 0x10; i < 4; i++, bit <<= 1) {
        s[0x40 / 4 + i] = 0;
        s[0xbc / 4 + i] = coinin[i];
        if (s[0x54 / 4 + i] == 0) {
            if (s[0xd4 / 4] & bit) s[0x54 / 4 + i] = 1;
        } else if ((coinsw & bit) == 0) s[0x54 / 4 + i] = 0;
        else s[0x54 / 4 + i]++;
        if (s[0x54 / 4 + i] > 6) { s[0x54 / 4 + i] = 0; held |= 1u << i; }
    }
    if (c[2] == 0) {
        for (i = 0; i < 4; i++) {
            if (s[0xd8 / 4] & (1u << i)) s[0x40 / 4 + i]++;
            s[0x40 / 4 + i] += s[0xbc / 4 + i];
        }
        ret = service_common(c, s, held, bk);
    } else {
        for (i = 0; i <= (int)c[1]; i++) {
            if (s[0xd8 / 4] & (1u << i)) s[0x40 / 4 + i]++;
            s[0x40 / 4 + i] += s[0xbc / 4 + i];
        }
        ret = service_individual(c, s, held, bk);
    }
    if (ret == 1) {
        for (i = 0; i < 4; i++) {
            bk[i] = s[0x10 / 4 + i];
            bk[4 + i] += s[0x10 / 4 + i] - old[i];
        }
    }
    bios_status(c, s, status);
    for (i = 0; i < 4; i++) s[0xbc / 4 + i] = 0;
    return ret;
}

static void bios_flags_default(uint8_t *dst) { memcpy(dst, (void *)(uintptr_t)BIOS_FLAGS, 0x14); }   /* +0x28 */
static void bios_conf_default(uint8_t *dst) { memcpy(dst, (void *)(uintptr_t)BIOS_CONF, 0x44); }     /* +0x2C */

/* FUN_8c0710fc: the library finds the boot ROM's table (here: the port's, at 0xAC018000 as the game's RAM has it) */
void FUN_8c0710fc(void)
{
    void **t = (void **)(uintptr_t)BIOS_TABLE;
    t[4] = (void *)bios_conf_check;
    t[5] = (void *)bios_rates;
    t[6] = (void *)bios_state_init;
    t[8] = (void *)bios_status;
    t[9] = (void *)bios_service;
    t[10] = (void *)bios_flags_default;
    t[11] = (void *)bios_conf_default;
    W(V_SVCTABLE) = 0xAC018000u;
}

/* the library's trampolines to the table (8C071150 and up: undecompiled, a jump through DAT_8c13bd74 + offset) */
#define TBL(off) (((void **)(uintptr_t)((W(V_SVCTABLE) & 0x1FFFFFFFu) | 0x8C000000u))[(off) / 4])
u32 FUN_8c071150(u32 *conf) { return ((u32 (*)(u32 *))TBL(0x10))(conf); }
const uint8_t *FUN_8c071160(int n) { return ((const uint8_t *(*)(int))TBL(0x14))(n); }
void FUN_8c071170(u32 *c, u32 *s, u32 *bk, uint8_t *st) { ((void (*)(u32 *, u32 *, u32 *, uint8_t *))TBL(0x18))(c, s, bk, st); }
void FUN_8c0711ae(u32 *c, u32 *s, uint8_t *st) { ((void (*)(u32 *, u32 *, uint8_t *))TBL(0x20))(c, s, st); }
uintptr_t FUN_8c0711bc(u32 *c, u32 *s, uint8_t *st, u32 sw, const u32 *coinin, u32 *bk)
{
    return ((uintptr_t (*)(u32 *, u32 *, uint8_t *, u32, const u32 *, u32 *))TBL(0x24))(c, s, st, sw, coinin, bk);
}
void FUN_8c0711dc(uint8_t *p) { ((void (*)(uint8_t *))TBL(0x28))(p); }
void FUN_8c0711ea(uint8_t *p) { ((void (*)(uint8_t *))TBL(0x2c))(p); }
int FUN_8c07117e(int shared) { (void)shared; return 0; }       /* +0x34 is not in this BIOS's table for us: no service mode change */

/* ---- the library's set-up (8C073070 and 8C072F60: undecompiled) ---- */
extern void nla_jvs_init_hooks(void);       /* 8C0728DC */
extern void nla_jvs_id_read(void);          /* 8C072E80 */
extern void nla_jvs_state_in(void);         /* 8C072F12: the SRAM's credit record back to the library */
extern uint32_t FUN_8c070930(void);         /* backup.c: the system area's check (sets the pointers into the SRAM) */
extern void nla_set_up_settings(void);      /* 8C07309E: FUN_8c0711dc(flags), FUN_8c0711ea(conf), then FUN_8c072f60(Country, 1) */

/* the board set-up: the board checked, the JVS bridge's hooks and its ID read, the DIP switches, the settings checked
   and the credit state started (the EEPROM's and the backup's copy of the settings are not read: the BIOS's are used) */
void FUN_8c072f60(int country, int one)
{
    (void)one;
    W(V_TESTMODE) = 0;
    W(V_DIP) = 0;
    W(0x8C13BEC8) = 0x4444444;
    FUN_8c072854();
    nla_jvs_init_hooks();
    nla_jvs_id_read();
    W(V_DIP) = B(V_INPUT6149 + 5) & 0xf;
    W(0x8C13BB00) = 0;
    W(0x8C13BD5C) = 0;
    W(BIOS_FLAGS) = (u32)country;
    W(V_C9D8) = 0;
    FUN_8c070930();                         /* the SRAM's system area checked (zeroed if neither copy is whole) */
    nla_jvs_state_in();                     /* the credits kept there */
    FUN_8c071150((u32 *)(uintptr_t)V_CONF);
    FUN_8c071170((u32 *)(uintptr_t)V_CONF, (u32 *)(uintptr_t)V_STATE, (u32 *)(uintptr_t)V_BACKUP, (uint8_t *)(uintptr_t)V_STATUS);
    FUN_8c0711ae((u32 *)(uintptr_t)V_CONF, (u32 *)(uintptr_t)V_STATE, (uint8_t *)(uintptr_t)V_STATUS);
}

/* FUN_8c073070: the library's start: the BIOS's words taken, the table found, the settings set up */
void FUN_8c073070(void)
{
    W(V_CA5C) = W(BIOS_F130);
    W(0xA0200004) = W(0xA0200000);
    FUN_8c0710fc();
    nla_set_up_settings();
}

/* the BIOS's settings at their addresses, before the game starts (main calls this) */
void ika_bios_init(void)
{
    static const u32 flags[5] = { 0, 1, 0, 1, 0 };     /* Japan, sound on, horizontal, 31K, GameID */
    static const u32 conf[17] = { 9, 1, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1 };
    memcpy((void *)(uintptr_t)BIOS_FLAGS, flags, sizeof flags);
    memcpy((void *)(uintptr_t)BIOS_CONF, conf, sizeof conf);
    board_rom_fill();
}
#endif  /* IKA_OWN */
