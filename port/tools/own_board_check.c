/* own_board_check.c: the port's own board (port/own/own_board.c) against the decompiled NAOMI board library on its
   emulated I/O board and the boot ROM's credit service (match/src's nla_*.c, nlb_*.c, nlc_*.c, host/jvs.c,
   host/bios.c): this file is the game. It is linked once with each (port/tools/own_check.sh) and plays the same rounds:
   a start, then 20,000 frames of random switches, coins and service presses, the calls the game makes, and what it
   gets back folded into a sum: the switch bytes and coin counters it reads out of the library's tables, each player's
   credits and status, the coin sounds, whether a start was paid for, and the credits' record in the backup memory.
   Rounds 0 to 2 have the board's settings: 0 as a cabinet is used, 1 a coin every other frame (the counters go past
   4,096), 2 the service switches pressed all the time and hardly a coin. The others have settings of their own (the
   chutes common or apart, the coins' worth, the bonus, free play), a third of them with many coins and a third with
   many service presses. Rounds 30 to 41 are the game's own part of the backup memory: its bytes kept and got back at
   sizes that fit and that do not, with a copy or a head spoiled in between. The two outputs must be the same file.

   The arcade's variables are in its image (work/main.bin, the argument), put where the game has it. Each round is a
   process of its own, so nothing is left from the one before. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

typedef uint32_t u32;

/* ---- what the game calls ---- */
void FUN_8c073070(void);
void FUN_8c0744ac(void);
void FUN_8c073732(void);
int FUN_8c0716be(void);
void FUN_8c073884(void);
u32 *FUN_8c07284e(void);
void FUN_8c073244(u32 *info);
int FUN_8c073358(void);
void FUN_8c073384(int pl, int sequence);
int FUN_8c073394(int pl, int sequence);
int FUN_8c0731e8(int size, void *bytes);
void FUN_8c073206(void);
/* ... and reads: main.c's jvs_read */
extern int nlaJAMMANodes;
extern char nlaJAMMAInput[31][512];
extern char *nlaJAMMAAcknowledgeIndex[31][256];
extern unsigned char nlaInput6149[16];
struct info { int node; char IDCode[128]; char v[3]; int e[3]; unsigned char Switch[3], Coin; unsigned char rest[13]; void *read; };   /* NLA_JAMMA_INFO */
extern struct info nlaJAMMAInfo[31];

/* ---- the host's side ---- */
int ika_frame_count;
void ika_jvs_frame(void);
static unsigned in_sw[2][2], in_sys, in_coin[2];
void mister_read_devices(unsigned out[2][2], unsigned *sys, unsigned coin_down[2])     /* host/jvs.c's devices */
{
    memcpy(out, in_sw, sizeof in_sw);
    *sys = in_sys;
    coin_down[0] = in_coin[0], coin_down[1] = in_coin[1];
}
static int mask;
int get_imask(void) { return mask; }
int set_imask(int level) { int old = mask; mask = level; return old; }

static u32 seed, sum = 2166136261u;
static u32 rnd(void) { seed = seed * 1664525u + 1013904223u; return seed >> 8; }
static void mix(const void *p, size_t n) { const uint8_t *b = p; while (n--) sum = (sum ^ *b++) * 16777619u; }
static void mix32(u32 v) { mix(&v, 4); }

/* the settings: MaxCredit, CabinetType, ChuteType, CoinFlag, CoinSetting, Sequence[8], CoinRate[2], BonusAdd,
   CreditRate (NLA_CREDIT_CONF) */
static u32 *settings(void);
static void settings_set(void);

#ifdef IKA_OWN
u32 *own_board_conf(void);
static u32 *settings(void) { return own_board_conf(); }
static void host_start(void) {}
static void settings_set(void) {}
#else
/* the decompiled library's settings, at the arcade's place; what it has from the rest of the program and the port */
extern u32 DAT_8c13bd94[17];
static u32 *settings(void) { return DAT_8c13bd94; }
/* (the players' status as the start worked it out by the settings it had: none) */
extern uint8_t DAT_8c13beb4[16];
static void settings_set(void) { memset(DAT_8c13beb4, 0, 16); }
int ika_board_map(void);
void ika_bios_init(void);
extern int (*nlaJAMMAAckFunctionTable[256])(void *);
#define H(a) int FUN_##a(void *);
H(8c074748) H(8c07479c) H(8c0747ac) H(8c074764) H(8c0747cc) H(8c074818) H(8c07484c) H(8c07488c) H(8c074910) H(8c074966)
H(8c0749ac) H(8c0749f2) H(8c074a1e)
#undef H
void kmWaitVBlank(void) {}
void FUN_8c02498c(int n, void *f) { (void)n; (void)f; }
void FUN_8c0716d6(void) {}
void FUN_8c071a94(void) {}
void LAB_8c071c40(void) {}
void FUN_8c070b62(void) {}
void FUN_8c070c08(void) {}
void FUN_8c070d8c(void) {}
void FUN_8c070f54(void) {}
void FUN_8c070fb6(void) {}
void FUN_8c070fba(void) {}
void FUN_8c0708ba(void) {}                      /* (the bank's check written: a stand-in in the port too) */
int FUN_8c0709e8(u32 *counter) { if (*counter != 0xFFFFFFFFu) ++*counter; return (int)*counter; }
u32 ika_aica_rd(u32 a, int size) { (void)a; (void)size; return 0; }    /* the clock */
static void host_start(void)
{
    /* the acknowledge handlers the image's table names by their arcade addresses: the host's */
    static const struct { u32 at; int (*f)(void *); } h[] = {
#define H(a) { 0x##a, FUN_##a },
        H(8c074748) H(8c07479c) H(8c0747ac) H(8c074764) H(8c0747cc) H(8c074818) H(8c07484c) H(8c07488c) H(8c074910)
        H(8c074966) H(8c0749ac) H(8c0749f2) H(8c074a1e) };
#undef H
    int i, k;
    for (i = 0; i < 256; i++)
        for (k = 0; k < (int)(sizeof h / sizeof h[0]); k++)
            if ((u32)(uintptr_t)nlaJAMMAAckFunctionTable[i] == (h[k].at | 0x8C000000u)) {
                nlaJAMMAAckFunctionTable[i] = h[k].f;
                break;
            }
    if (mmap((void *)0xA05F7000u, 0x1000, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0) == MAP_FAILED ||
        ika_board_map() != 0) {
        fprintf(stderr, "own_board_check: the board's registers\n");
        exit(1);
    }
    ika_bios_init();
}
#endif

#define FRAMES 20000

static void round_of(int round)
{
    u32 *c, info[4 * 4 + 3 + 8];
    int f, i, p, hold[2] = { 0, 0 }, coin_gap[2] = { 0, 0 };
    int kind = round < 3 ? round : round % 3;       /* 0 as used, 1 many coins, 2 many service presses */
    u32 coin_in = kind == 1 ? 6 : kind == 2 ? 2500 : 60, press_in = kind == 2 ? 12 : 150;

    seed = 0x2468ACEu + (u32)round * 7919u;
    host_start();
    FUN_8c073070();
    FUN_8c0744ac();
    c = settings();
    if (round >= 3) {
        c[0] = 1 + rnd() % 24;                  /* the most credits */
        c[1] = rnd() % 4;                       /* the players, less one */
        c[2] = rnd() % 2;                       /* a chute each */
        c[3] = rnd() % 5 == 0;                  /* free play */
        for (i = 0; i < 8; i++) c[5 + i] = 1 + rnd() % 5;
        c[13] = 1 + rnd() % 9, c[14] = 1 + rnd() % 9;
        c[15] = rnd() % 10;
        c[16] = 1 + rnd() % 9;
    }
    settings_set();
    for (i = 0; i < 4; i++) FUN_8c073384(i, 0);
    mix(c, 17 * 4);
    mix(FUN_8c07284e(), 16);
    mix(nlaInput6149, 16);
    for (f = 0; f < FRAMES; f++) {
        int node, players, bytes, coins;
        const char *q;

        ika_frame_count++;
        /* the switches: anything; the service switches down for a few frames now and then; coins now and then */
        for (p = 0; p < 2; p++) {
            in_sw[p][0] = rnd() & 0xBF, in_sw[p][1] = rnd() & 0xF0;
            if (hold[p] > 0) hold[p]--, in_sw[p][0] |= 0x40;
            else if (rnd() % press_in == 0) hold[p] = 1 + (int)(rnd() % 14);
            if (round == 1) in_coin[p] = (unsigned)(f + p) & 1;
            else if (coin_gap[p] > 0) coin_gap[p]--, in_coin[p] = 0;
            else in_coin[p] = rnd() % coin_in == 0, coin_gap[p] = in_coin[p] ? (int)(rnd() % 3) : 0;
        }
        in_sys = rnd() % 200 == 0 ? 0x80 : 0;
        ika_jvs_frame();
        /* the frame, as main has it */
        FUN_8c073732();
        if (FUN_8c0716be() != 0) FUN_8c073884();
        /* jvs_read */
        node = nlaJAMMANodes != 0;
        players = nlaJAMMAInfo[node].Switch[0], bytes = nlaJAMMAInfo[node].Switch[2], coins = nlaJAMMAInfo[node].Coin;
        mix32((u32)(node | players << 8 | bytes << 16 | coins << 24));
        q = nlaJAMMAInput[node] + (int)(intptr_t)nlaJAMMAAcknowledgeIndex[node][0x20];
        mix(q, 2 + (size_t)(players * bytes));
        q = nlaJAMMAInput[node] + (int)(intptr_t)nlaJAMMAAcknowledgeIndex[node][0x21];
        mix(q, 1 + (size_t)coins * 2);
        /* the attract's and the game's calls */
        if (rnd() % 3 == 0) FUN_8c073384((int)(rnd() % 4), (int)(rnd() % 2));
        if (rnd() % 400 == 0) FUN_8c073384((int)(rnd() % 4), (int)(rnd() % 8));
        memset(info, 0xEE, sizeof info);
        FUN_8c073244(info);
        mix(info, sizeof info);
        if (rnd() % 2 == 0) mix32((u32)FUN_8c073358());
        if (rnd() % 90 == 0) {
            int pl = (int)(rnd() % 4), seq = (int)(rnd() % (rnd() % 8 == 0 ? 8 : 2));
            mix32((u32)FUN_8c073394(pl, seq));
            FUN_8c073244(info);
            mix(info, sizeof info);
        }
        if (f % 64 == 63) mix((const void *)(uintptr_t)0xA0200010u, 0xE0);     /* the credits' record */
    }
    {
        const u32 *k = (const u32 *)(uintptr_t)0xA0200010u;
        printf("round %d: %08x (credits %u %u, coins %u, credits by coin %u and by service %u, starts %u)\n", round, sum,
               k[0], k[1], k[12], k[13], k[14], k[16] + k[17] + k[24] + k[25]);
    }
}

/* the game's own part of the backup memory: kept, spoiled, got back */
static void backup_round(int round)
{
    static uint8_t bytes[2][20004];
    uint8_t *sram = (uint8_t *)(uintptr_t)0xA0200000u, *mine = bytes[0];
    int size = 15492, step, got = 0, kept = 0, none = 0, i;

    seed = 0x1357BDFu + (u32)round * 104729u;
    for (step = 0; step < 4000; step++) {
        u32 what = rnd() % 16;

        if (what < 5 || step == 0) {
            /* a start: the size as it was, now and then another, or one that cannot be kept */
            int r;
            if (step == 0 || rnd() % 6 == 0) size = rnd() % 9 == 0 ? (int)(rnd() % 3 == 0 ? 0 : 16117 + rnd() % 9000) : rnd() % 9 == 0 ? 16116 - (int)(rnd() % 5) : 1 + (int)(rnd() % 16116);
            if (rnd() % 7 == 0) mine = bytes[rnd() % 2];
            for (i = 0; i < 20000; i += 97) mine[i] = (uint8_t)rnd();
            r = FUN_8c0731e8(size, mine);
            mix32((u32)r);
            if (r >= 0) mix(mine, (size_t)size), got++;
            none += r == 3;
        } else if (what < 9) {
            /* kept; one time in four the second copy is still the one before (the power went between the two) */
            static uint8_t before[0x8000];
            int half = rnd() % 4 == 0;
            memcpy(before, sram, 0x8000);
            for (i = 0; i < 40; i++) bytes[rnd() % 2][rnd() % 16000] = (uint8_t)rnd();
            FUN_8c073206();
            if (half) {
                u32 room = *(u32 *)(sram + 0x200);
                if (room != 0 && room == *(u32 *)(before + 0x210) && 0x218 + 2 * room <= 0x8000) {
                    memcpy(sram + 0x208, before + 0x208, 16);
                    memcpy(sram + 0x218 + room, before + 0x218 + room, room);
                }
            }
            kept++;
        } else if (what < 15) {
            /* a byte spoiled: in a head, in a copy, anywhere */
            u32 at = what < 11 ? 0x1F8 + rnd() % 0x20 : what < 14 ? 0x218 + rnd() % 0x7DE8 : rnd() % 0x8000;
            if (rnd() % 3) sram[at] ^= (uint8_t)(1u << rnd() % 8);
            else sram[at] = (uint8_t)rnd();
        } else {
            memset(sram + 0x1F8, 0, 0x8000 - 0x1F8);
        }
        mix(sram + 0x1F8, 0x8000 - 0x1F8);
    }
    printf("round %d: %08x (the game's part got back %d times, %d of them none whole; kept %d times)\n", round, sum, got, none, kept);
}

int main(int argc, char **argv)
{
    FILE *img;
    uint8_t *ram = mmap((void *)0x8C000000u, 0x1000000, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    void *sram = mmap((void *)0xA0200000u, 0x8000, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    int round;

    if (argc < 2 || ram == MAP_FAILED || sram == MAP_FAILED || (img = fopen(argv[1], "rb")) == NULL ||
        fread(ram + 0x20000, 1, 0x100000, img) == 0) {
        fprintf(stderr, "own_board_check main.bin\n");
        return 1;
    }
    memset(ram + 0x100000, 0, 0x100000);       /* the game's variables start clear */
    for (round = 0; round < 42; round++) {
        int st = 0;
        pid_t pid;

        fflush(stdout);
        pid = fork();
        if (pid == 0) {
            if (round < 30) round_of(round);
            else backup_round(round);
            fflush(stdout);
            _exit(0);
        }
        if (pid < 0 || waitpid(pid, &st, 0) != pid || !WIFEXITED(st) || WEXITSTATUS(st) != 0) {
            printf("round %d: the game stopped (%d)\n", round, st);
            return 1;
        }
    }
    return 0;
}
