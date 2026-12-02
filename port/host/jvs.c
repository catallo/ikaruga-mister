/* jvs.c: the NAOMI's JVS I/O board (837-13551 style) and the Maple bus it hangs on. Sega's library code (match/src,
   nla_jvs.c, nlc_jamma_*.c, nlb_*.c) runs as it is, native; below it, FUN_8c025e34 (Shinobi's Maple transmit)
   and FUN_8c0242f8 (the port record) are this file's: the library's packets (0x13 auto command, 0x15 acknowledge
   request, 0x17 request, 0x21 head request, 0x31 ports, 0x33 and 0x35 request and acknowledge in one, and the 0x82
   poll) are answered as the NAOMI's JVS bridge (315-6149) and the I/O board would: the board's replies are built
   from the keyboard and pads below, and its coin counters count as the board does (up on each coin switch edge,
   down by the decrement command). The library's acknowledge handlers (the 13 routines the table at 8C0DD574 points
   to, nlajfunc.c) are here too, since nothing decompiles them yet. The board is Sega's standard JVS I/O: 2
   players, 13 switches in 2 bytes each, 2 coin slots, and the main board's test switch in the system byte.
   Inputs: the keyboard, SDL game controllers, and IKA_PRESS=frame:key,... (each held 5 frames from that frame):
   coin coin2 start start2 up down left right b1 b2 b3 b4 b5 b6 test service; p2 prefix (p2up, p2b1) for player 2.
     keyboard  P1: arrows, Z X C = buttons 1-3, 1 start, 5 coin;  P2: I J K L, R T Y, 2 start, 6 coin
               F2 test, 9 service (P1's service switch)
     controller: d-pad or left stick, A B X = buttons 1-3, Start, Back = coin (first pad P1, second P2) */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "host.h"
#ifdef IKA_SDL
#include <SDL.h>
#endif

/* JVS bits (nlajamma.h): byte 0 */
#define SW_START 0x80
#define SW_SERVICE 0x40
#define SW_UP 0x20
#define SW_DOWN 0x10
#define SW_LEFT 0x08
#define SW_RIGHT 0x04
#define SW_B1 0x02
#define SW_B2 0x01
/* byte 1: push 3..6 */
#define SW_B3 0x80
#define SW_B4 0x40
#define SW_B5 0x20
#define SW_B6 0x10
#define SYS_TEST 0x80
#define NLA_REPORT_PARAMETER_ERROR1 2    /* nlajamma.h */

static unsigned sw[2][2];               /* the players' two switch bytes */
static unsigned sys_byte;
static unsigned coins[2];               /* the coin slots' counters (14 bits), as the board counts them */

/* ---- scripted presses ---- */
static struct { int frame; unsigned player, sw0, sw1, sys, coin, start; } press[256];
static int npress, press_parsed;

static void parse_press(void)
{
    static const struct { const char *name; unsigned b0, b1; } keys[] = {
        { "start", SW_START, 0 }, { "service", SW_SERVICE, 0 }, { "up", SW_UP, 0 }, { "down", SW_DOWN, 0 },
        { "left", SW_LEFT, 0 }, { "right", SW_RIGHT, 0 }, { "b1", SW_B1, 0 }, { "b2", SW_B2, 0 },
        { "b3", 0, SW_B3 }, { "b4", 0, SW_B4 }, { "b5", 0, SW_B5 }, { "b6", 0, SW_B6 },
        { "shot", SW_B1, 0 }, { "switch", SW_B2, 0 }, { "release", 0, SW_B3 }, { 0, 0, 0 } };
    const char *s = getenv("IKA_PRESS");
    press_parsed = 1;
    while (s && *s && npress < 256) {
        int fr = (int)strtol(s, (char **)&s, 10), i, p2 = 0;
        char name[32];
        size_t n;
        if (*s != ':') break;
        s++;
        n = strcspn(s, ",");
        snprintf(name, sizeof name, "%.*s", (int)(n < 31 ? n : 31), s);
        s += n;
        if (*s == ',') s++;
        press[npress].frame = fr;
        memset(&press[npress].player, 0, sizeof press[npress] - sizeof press[npress].frame);
        {
            const char *k = name;
            if (!strncmp(k, "p2", 2)) p2 = 1, k += 2;
            press[npress].player = (unsigned)p2;
            if (!strcmp(k, "coin")) press[npress].coin = 1;
            else if (!strcmp(k, "coin2")) press[npress].coin = 2;
            else if (!strcmp(k, "start2")) press[npress].player = 1, press[npress].sw0 = SW_START;
            else if (!strcmp(k, "test")) press[npress].sys = SYS_TEST;
            else {
                for (i = 0; keys[i].name; i++)
                    if (!strcmp(k, keys[i].name)) {
                        press[npress].sw0 = keys[i].b0, press[npress].sw1 = keys[i].b1;
                        break;
                    }
                if (!keys[i].name) { fprintf(stderr, "ika: IKA_PRESS: unknown key '%s'\n", name); continue; }
            }
        }
        npress++;
    }
}

/* ---- the devices ---- */
#ifdef IKA_SDL
static SDL_GameController *pad[2];

static void pads_open(void)
{
    int i;
    for (i = 0; i < SDL_NumJoysticks(); i++) {
        int s;
        if (!SDL_IsGameController(i)) continue;
        for (s = 0; s < 2; s++) {
            if (pad[s]) continue;
            pad[s] = SDL_GameControllerOpen(i);
            if (pad[s]) fprintf(stderr, "ika: controller %d: player %d: %s\n", i, s + 1, SDL_GameControllerName(pad[s]));
            break;
        }
    }
}

void ika_input_event(const void *e)
{
    const SDL_Event *ev = e;
    int s;
    if (ev->type == SDL_CONTROLLERDEVICEADDED) pads_open();
    else if (ev->type == SDL_CONTROLLERDEVICEREMOVED) {
        for (s = 0; s < 2; s++)
            if (pad[s] && SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad[s])) == ev->cdevice.which) {
                SDL_GameControllerClose(pad[s]);
                pad[s] = 0;
            }
    }
}

static unsigned coin_held[2];
static void read_devices(unsigned out[2][2], unsigned *sys, unsigned coin_down[2])
{
    static const struct { int sc[2]; unsigned b0, b1; } kb[2][14] = {
        { { { SDL_SCANCODE_UP }, SW_UP }, { { SDL_SCANCODE_DOWN }, SW_DOWN }, { { SDL_SCANCODE_LEFT }, SW_LEFT },
          { { SDL_SCANCODE_RIGHT }, SW_RIGHT }, { { SDL_SCANCODE_Z }, SW_B1 }, { { SDL_SCANCODE_X }, SW_B2 },
          { { SDL_SCANCODE_C, 0 }, 0, SW_B3 }, { { SDL_SCANCODE_1 }, SW_START }, { { SDL_SCANCODE_9 }, SW_SERVICE } },
        { { { SDL_SCANCODE_I }, SW_UP }, { { SDL_SCANCODE_K }, SW_DOWN }, { { SDL_SCANCODE_J }, SW_LEFT },
          { { SDL_SCANCODE_L }, SW_RIGHT }, { { SDL_SCANCODE_R }, SW_B1 }, { { SDL_SCANCODE_T }, SW_B2 },
          { { SDL_SCANCODE_Y, 0 }, 0, SW_B3 }, { { SDL_SCANCODE_2 }, SW_START } } };
    const Uint8 *ks = SDL_GetKeyboardState(NULL);
    int p, i;
    for (p = 0; p < 2; p++) {
        for (i = 0; i < 14 && kb[p][i].sc[0]; i++)
            if (ks[kb[p][i].sc[0]]) out[p][0] |= kb[p][i].b0, out[p][1] |= kb[p][i].b1;
        if (pad[p]) {
            SDL_GameController *c = pad[p];
            int ax = SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_LEFTX);
            int ay = SDL_GameControllerGetAxis(c, SDL_CONTROLLER_AXIS_LEFTY);
            if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_DPAD_UP) || ay < -12000) out[p][0] |= SW_UP;
            if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_DPAD_DOWN) || ay > 12000) out[p][0] |= SW_DOWN;
            if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_DPAD_LEFT) || ax < -12000) out[p][0] |= SW_LEFT;
            if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_DPAD_RIGHT) || ax > 12000) out[p][0] |= SW_RIGHT;
            if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_A)) out[p][0] |= SW_B1;
            if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_B)) out[p][0] |= SW_B2;
            if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_X)) out[p][1] |= SW_B3;
            if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_START)) out[p][0] |= SW_START;
            if (SDL_GameControllerGetButton(c, SDL_CONTROLLER_BUTTON_BACK)) coin_down[p] = 1;
        }
    }
    if (ks[SDL_SCANCODE_5]) coin_down[0] = 1;
    if (ks[SDL_SCANCODE_6]) coin_down[1] = 1;
    if (ks[SDL_SCANCODE_F2]) *sys |= SYS_TEST;
    {   /* F9: a capture of the next frame (video.c) */
        static int f9_was;
        extern void ika_capture_request(void);
        if (ks[SDL_SCANCODE_F9] && !f9_was) ika_capture_request();
        f9_was = ks[SDL_SCANCODE_F9];
    }
    (void)coin_held;
}
#elif defined(IKA_MISTER)
#include "../mister/mister_front.h"
static void pads_open(void) {}
static void read_devices(unsigned out[2][2], unsigned *s, unsigned c[2]) { mister_read_devices(out, s, c); }
#else
static void pads_open(void) {}
static void read_devices(unsigned out[2][2], unsigned *s, unsigned c[2]) { (void)out; (void)s; (void)c; }
#endif


/* ---- the frame: the board's inputs sampled (njWaitVBlank calls this once a frame) ---- */
void ika_jvs_frame(void)
{
    static unsigned coin_prev[2];
    unsigned coin_down[2] = { 0, 0 }, s[2][2] = { { 0, 0 }, { 0, 0 } }, sys = 0;
    int i, f = ika_frame_count;

    if (!press_parsed) { parse_press(); pads_open(); }
    read_devices(s, &sys, coin_down);
    {   /* IKA_AUTOFIRE=frame (a test's): from that frame player 1's shot is held, let go one frame in every 32 (a whole
           stage run with nobody at the controls: the ship fires) */
        static int from = -2;
        if (from == -2) from = getenv("IKA_AUTOFIRE") ? atoi(getenv("IKA_AUTOFIRE")) : -1;
        if (from >= 0 && f >= from && (f & 31) != 0) s[0][0] |= SW_B1;
    }
    for (i = 0; i < npress; i++)
        if (f >= press[i].frame && f < press[i].frame + 5) {
            s[press[i].player][0] |= press[i].sw0;
            s[press[i].player][1] |= press[i].sw1;
            sys |= press[i].sys;
            if (press[i].coin) coin_down[press[i].coin - 1] = 1;
        }
    {   /* the Test switch opens the game's own menu (host/lib.c, ika_menu_request): on the board it ends the game for
           the BIOS's test program, which the port has not (IKA_TESTKEY=1: the switch as the board's, a test's) */
        static unsigned was;
        static int board = -1;
        extern int ika_menu_request;
        if (board < 0) board = getenv("IKA_TESTKEY") != NULL && atoi(getenv("IKA_TESTKEY")) != 0;
#ifdef IKA_PROG_TEST
        board = 1;                      /* the test program reads the Test and Service switches itself */
        {   /* The port's own, for a pad or a panel with no Test and Service buttons: in the test menu's pages player
               1's down is Service too (the cursor moves) and the shot is Test too (it chooses). Not on the INPUT TEST
               page (tm_page_state's page 1, 8C0BA6D8), which shows every switch as it is: there only the two held
               together are Test and Service together, which is what leaves that page. IKA_TEST_PLAIN=1: none of it */
            static int plain = -1;
            unsigned down = s[0][0] & SW_DOWN, shot = s[0][0] & SW_B1;
            if (plain < 0) plain = getenv("IKA_TEST_PLAIN") != NULL && atoi(getenv("IKA_TEST_PLAIN")) != 0;
            if (!plain) {
                if (*(volatile int16_t *)0x8C0BA6D8 != 1) {
                    if (down) s[0][0] |= SW_SERVICE;
                    if (shot) sys |= SYS_TEST;
                } else if (down && shot) {
                    s[0][0] |= SW_SERVICE;
                    sys |= SYS_TEST;
                }
            }
        }
#endif
        if (!board) {
#ifdef IKA_MISTER
            /* the MiSTer: the Test switch ends the game with 20, and the wrapper runs the test program (the GAME TEST
               MENU, as the board's BIOS does) and then the game again; the game's own menu is the OSD's entry
               (mister_input.c gives it as ika_menu_request) */
            if ((sys & SYS_TEST) && !(was & SYS_TEST)) { extern int ika_exit_code; ika_exit_code = 20; }
#else
            if ((sys & SYS_TEST) && !(was & SYS_TEST)) ika_menu_request = 1;
#endif
            was = sys;
            sys &= ~(unsigned)SYS_TEST;
        }
    }
    for (i = 0; i < 2; i++) {
        if (coin_down[i] && !coin_prev[i]) coins[i] = (coins[i] + 1) & 0x3FFF;     /* the board's counter: up on the edge */
        coin_prev[i] = coin_down[i];
    }
    memcpy(sw, s, sizeof sw);
    sys_byte = sys;
}

#ifdef IKA_OWN
/* ---- the port's own board (own/own_board.c) takes the switches and the coin counters as they are: no bus, no
   packets, no I/O board answering them ---- */
void ika_board_read(unsigned char out[2][2], unsigned *system, unsigned count[2])
{
    int p, i;
    for (p = 0; p < 2; p++) {
        for (i = 0; i < 2; i++) out[p][i] = (unsigned char)sw[p][i];
        count[p] = coins[p];
    }
    *system = sys_byte;
}

/* a slot's counter taken down by count (a board's counters have 14 bits) */
void ika_board_coins_down(int slot, unsigned count)
{
    coins[slot] = (coins[slot] - count) & 0x3FFF;
}
#else
/* ---- the I/O board (837-13551 style), answering JVS commands: each command's report is appended to rep ---- */
#define BOARD_ID "SEGA ENTERPRISES,LTD.;I/O BD JVS;837-13551;Ver1.00;98/10"
static int board_addr;                  /* 0 until the address-set command (0xF1) gives it one */
static int sense = 0x8d;                /* the SENSE line: 5 V until the board has its address, then 0 V (the last board) */

/* what one command asks of the board; returns the bytes of the command used, the report appended at *rp. A status
   other than 1 (2: unknown command) stops the packet */
static int board_cmd(const uint8_t *c, int left, uint8_t **rp, int *status)
{
    uint8_t *r = *rp;
    int n, i, p;
    switch (c[0]) {
    case 0x10: *r++ = 1; memcpy(r, BOARD_ID, sizeof BOARD_ID); r += sizeof BOARD_ID; n = 1; break;
    case 0x11: *r++ = 1; *r++ = 0x13; n = 1; break;         /* command format 1.3 */
    case 0x12: *r++ = 1; *r++ = 0x20; n = 1; break;         /* JAMMA video standard 2.0 */
    case 0x13: *r++ = 1; *r++ = 0x10; n = 1; break;         /* communication version 1.0 */
    case 0x14: {                                            /* functions: switches (2 players, 13), coins (2), drivers (6) */
        static const uint8_t f[] = { 1, 1, 2, 13, 0, 2, 2, 0, 0, 0x12, 6, 0, 0, 0 };
        memcpy(r, f, sizeof f); r += sizeof f; n = 1; break; }
    case 0x20:                                              /* the switches: the system byte, then each player's bytes */
        if (left < 3) { *status = 2; return left; }
        if (c[1] > 2 || c[2] > 2) { *r++ = 2; n = 3; break; }
        *r++ = 1;
        *r++ = (uint8_t)sys_byte;
        for (p = 0; p < c[1]; p++)
            for (i = 0; i < c[2]; i++) *r++ = (uint8_t)sw[p][i];
        n = 3; break;
    case 0x21:                                              /* the coins: each slot's condition (0) and 14-bit count */
        if (left < 2) { *status = 2; return left; }
        if (c[1] > 2) { *r++ = 2; n = 2; break; }
        *r++ = 1;
        for (p = 0; p < c[1]; p++) *r++ = (uint8_t)(coins[p] >> 8), *r++ = (uint8_t)coins[p];
        n = 2; break;
    case 0x30: case 0x35:                                   /* coin decrement / increment: slot, count (16 bits) */
        if (left < 4) { *status = 2; return left; }
        if (c[1] >= 1 && c[1] <= 2) {
            unsigned v = (unsigned)c[2] << 8 | c[3];
            coins[c[1] - 1] = (c[0] == 0x30 ? coins[c[1] - 1] - v : coins[c[1] - 1] + v) & 0x3FFF;
        }
        *r++ = 1; n = 4; break;
    case 0xF0: board_addr = 0; sense = 0x8d; n = 2; break;  /* reset: no report */
    case 0xF1: board_addr = c[1]; sense = 0x8e; *r++ = 1; n = 2; break;
    default: *status = 2; return left;
    }
    *rp = r;
    return n;
}

/* an acknowledge (NLA_JAMMA_ACKNOWLEDGE, nlam.h) for the commands cmd[0..n) to board node: its header, the JVS packet
   (sync, node, byte count, status, the reports, the sum). PacketByte counts the bytes after the first three, so the
   next acknowledge (a two-board request) follows 3 + PacketByte on. Returns its length */
static int board_ack(uint8_t *a, int id, int node, const uint8_t *cmd, int n)
{
    uint8_t rep[256], *rp = rep;
    int status = 1, pos = 0, len, k, sum = 0;
    int mine = node == 0xFF || (board_addr && node == board_addr);
    while (mine && pos < n && status == 1) pos += board_cmd(cmd + pos, n - pos, &rp, &status);
    len = (int)(rp - rep);
    a[0] = (uint8_t)id;
    a[1] = (uint8_t)sense;
    a[2] = (uint8_t)node;
    if (!mine) {                        /* nobody there: the bridge's acknowledge timeout (5) */
        a[3] = 5; a[4] = 0; memset(a + 5, 0, 8);
        return 13;
    }
    a[3] = 0;                           /* NLA_JAMMA_ACK_OK */
    a[4] = (uint8_t)(len + 2 + 5);      /* Byte + 5 */
    a[5] = 0xE0;                        /* the JVS sync */
    a[6] = 0;                           /* to the main board */
    a[7] = (uint8_t)(len + 2);          /* the status, the reports and the sum */
    a[8] = (uint8_t)status;
    memcpy(a + 9, rep, len);
    for (k = 6; k < 9 + len; k++) sum += a[k];
    a[9 + len] = (uint8_t)sum;
    return 10 + len;
}

/* ---- the Maple bus: Shinobi's transmit and the port records ---- */
static uint8_t reply[0x400];            /* the last reply: its bytes 5-20 the NAOMI board's own ports, the acknowledge at 0x15 */
static uint8_t pending[256];            /* the acknowledge of the last 0x17 request, kept for the 0x15 acknowledge request */
static uint8_t autocmd[32][32];         /* each board's automatic command (the 0x13 packets) */
static int autolen[32];
static const uint8_t ports_in[16] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
                                      0xFF, 0xFF };    /* nothing pressed on the main board's own ports, the DIP switches off */

struct port_rec { uint8_t unk[8]; uint8_t *reply; uint8_t unk2[12]; };
static struct port_rec *port0(void) { return (struct port_rec *)(uintptr_t)0x8C11739Cu; }
/* FUN_8c0242f8: a port's record (24 bytes each from 8C11739C); the host puts the reply's address at +8 */
void *FUN_8c0242f8(int port)
{
    struct port_rec *p = port0() + port;
    p->reply = reply;
    return p;
}

static void put_ports(void) { memcpy(reply + 5, ports_in, 16); }

/* a request to board `node` with the packet's commands, then the board's automatic command */
static int exec_node(uint8_t *a, int id, int node, const uint8_t *cmd, int n)
{
    uint8_t buf[96];
    int al = node >= 0 && node < 32 && node != 0xFF ? autolen[node] : 0;
    if (n > 64) n = 64;
    memcpy(buf, cmd, n);
    if (al) memcpy(buf + n, autocmd[node], al);
    return board_ack(a, id, node, buf, n + al);
}

/* FUN_8c025e34 (Shinobi's Maple transmit: port, function, ..., the packet, its length in words): the JVS bridge's
   commands. 0: sent. The reply is ready at once, so the library never sees it busy (-1) */
int FUN_8c025e34(int port, int func, int c, int d, const uint8_t *p, int words)
{
    (void)port; (void)c; (void)d; (void)words;
    reply[0] = 0;
    if (func == 0x82) {                 /* the bridge's identification: two halves of a 56-byte string (NUL ended) */
        static const char id[56] = "315-6149    COPYRIGHT SEGA ENTERPRISES LTD. 1998";
        memset(reply, 0, 80);
        memcpy(reply + 4, id, 28);
        memcpy(reply + 36, id + 28, 28);
        FUN_8c0242f8(0);
        return 0;
    }
    if (func != 0x86 || !p) return 0;
    switch (p[0]) {
    case 0x13:                          /* the automatic command of board p[1]: its bytes p[2], then p[3..] */
        if (p[1] < 32 && p[2] <= 32) { autolen[p[1]] = p[2]; memcpy(autocmd[p[1]], p + 3, p[2]); }
        break;
    case 0x17:                          /* a request: id p[5], node p[6], count p[7], commands p[8..] */
        if (p[7] <= 12) exec_node(pending, p[5], p[6], p + 8, p[7]);
        break;
    case 0x15:                          /* the acknowledge of the last request */
        put_ports();
        memcpy(reply + 0x15, pending, sizeof pending);
        break;
    case 0x33:                          /* request and acknowledge in one: id p[5], node p[6], count p[7], commands */
        if (p[7] <= 12) { put_ports(); exec_node(reply + 0x15, p[5], p[6], p + 8, p[7]); }
        break;
    case 0x35: {                        /* two boards in one: id p[5], 2, then each board's node, count and commands */
        const uint8_t *q = p + 7;
        uint8_t *a = reply + 0x15;
        int k;
        put_ports();
        for (k = 0; k < 2; k++) {
            int node = q[0], cnt = q[1];
            a += exec_node(a, p[5], node, q + 2, cnt);
            q += 2 + cnt;
        }
        break; }
    case 0x21: case 0x31:               /* the head command, the ports out: nothing to the board */
        put_ports();
        break;
    }
    FUN_8c0242f8(0);
    return 0;
}

/* ---- the library's acknowledge handlers (nlajfunc.c: the table at 8C0DD574): each takes its command and its
   report off the two streams and returns the report code (1: good) ---- */
typedef struct { int ackbytes, combytes; uint8_t *com, *ack; } AckInfo;
static int ack_take(AckInfo *i) { int r = *i->ack; i->ack++; i->ackbytes--; return r; }
static void com_skip(AckInfo *i, int n) { i->com += n; i->combytes -= n; }
static void ack_skip(AckInfo *i, int n) { i->ack += n; i->ackbytes -= n; }

int FUN_8c074748(AckInfo *i) { com_skip(i, 2); return 1; }                                   /* 0xF0: reset */
int FUN_8c07479c(AckInfo *i) { com_skip(i, 1); return 1; }                                   /* 0xF2 */
int FUN_8c0747ac(AckInfo *i) { int r = ack_take(i); com_skip(i, 1); return r; }               /* 0xF1: set address */
int FUN_8c074764(AckInfo *i)                                                                  /* 0x15: the main board's ID */
{
    int r = ack_take(i);
    com_skip(i, 1);
    while (*i->com != 0) com_skip(i, 1);
    return r;
}
int FUN_8c0747cc(AckInfo *i)                                    /* 0x32, 0x34: a count and its bytes; a report only */
{
    int r = ack_take(i), n;
    com_skip(i, 1);
    n = *i->com;
    com_skip(i, 1 + n);
    return r;
}
int FUN_8c074818(AckInfo *i)                                    /* 0x11-0x13, 0x24: the report and one byte */
{
    int r = ack_take(i);
    com_skip(i, 1);
    if (r != NLA_REPORT_PARAMETER_ERROR1) ack_skip(i, 1);
    return r;
}
int FUN_8c07484c(AckInfo *i)                                    /* 0x10, 0x14: the report and a string */
{
    int r = ack_take(i);
    com_skip(i, 1);
    if (r != NLA_REPORT_PARAMETER_ERROR1)
        while (*i->ack != 0) ack_skip(i, 1);
    return r;
}
int FUN_8c07488c(AckInfo *i)                                    /* 0x20: the switches: the system byte, then players * bytes */
{
    int r = ack_take(i), pl, by;
    com_skip(i, 1);
    pl = *i->com; com_skip(i, 1);
    by = *i->com; com_skip(i, 1);
    if (r != NLA_REPORT_PARAMETER_ERROR1) ack_skip(i, 1 + pl * by);
    return r;
}
int FUN_8c074910(AckInfo *i)                                    /* 0x21-0x23: a count of channels, two bytes each */
{
    int r = ack_take(i), n;
    com_skip(i, 1);
    n = *i->com; com_skip(i, 1);
    if (r != NLA_REPORT_PARAMETER_ERROR1) ack_skip(i, n * 2);
    return r;
}
int FUN_8c074966(AckInfo *i)                                    /* 0x25: the screen position: four bytes */
{
    int r = ack_take(i);
    com_skip(i, 2);
    if (r != NLA_REPORT_PARAMETER_ERROR1) ack_skip(i, 4);
    return r;
}
int FUN_8c0749ac(AckInfo *i) { return FUN_8c074966(i); }       /* 0x2E: the hopper's count: four bytes */
int FUN_8c0749f2(AckInfo *i) { int r = ack_take(i); com_skip(i, 4); return r; }   /* 0x30, 0x31, 0x35, 0x36: slot and count */
int FUN_8c074a1e(AckInfo *i)                                    /* 0x33: analog out: channels * 2 bytes; always good */
{
    int ch;
    ack_take(i);
    com_skip(i, 1);
    ch = *i->com;
    com_skip(i, ch * 2);
    return 1;
}
#endif  /* IKA_OWN */
