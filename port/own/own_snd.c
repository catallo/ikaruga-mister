/* own_snd.c: the port's own sound library (OWNLIB_PLAN.md), in place of Sega's (sd_*.c and sd2_*.c: 47 files).

   The sounds are made by the disc's own driver (MANATEE.DRV), a program for the AICA's ARM7, which the port runs on
   its emulated chip (port/snd, host/snd_host.c). This file is the SH-4's side of it: it puts the driver and the
   sound banks into sound memory, queues the driver's commands and hands them over at each vertical blank, moves the
   ports' fades, and reads the ports' states back.

   What it has to agree with is the driver's interface, in sound memory:
     - six addresses at 0xC0: at 0xC4 the ports' records (0x40 bytes: MIDI port n is record n, one-shot port n record
       8 + n), at 0xC8 the hand-over block (byte 0: commands are waiting; the word at 0x18 counts the driver's turns),
       at 0xCC the bank map, at 0xD0 the commands' buffer; the word at 0xF8 says 'EXEC' once the driver runs;
     - a command is 16 bytes: its number, a byte never written (0xFF), then up to 14 bytes of arguments. They go over
       32 at a time at most, an even number of them, when the driver has taken the last lot;
     - a bank is told to the driver by its address and size in the bank map, then copied to that address.

   The emulated ARM7 runs in step with the game's frames, and a little more at every read of sound memory (the port's
   G2 bus, host/g2.c: 128 cycles a read, so that a wait for the driver ends). So the reads here are the arcade
   library's, in its order: a port's state is read field by field although the game looks only at its flags, and the
   driver's hand-over byte is read before each lot of commands. With that the samples the chip makes are the same,
   every one of them, as with the decompiled library (port/tools/own_full_check.sh).

   Left out, because the game has none: the PCM streams, the ports' pitch, the CPU's way of copying to sound memory,
   a bank or an MLT's segment sent in more than one piece. The arcade's finish (it asks the driver to stop and waits
   for its answer) is a plain stop here: the commands still queued go over, then the ARM7 is held and sound memory
   filled as at the start. */
#include "sdk.h"
#include <sg_sd.h>

extern int get_imask(void);
extern int set_imask(int level);
extern Uint32 ika_aica_rd(Uint32 addr, int size);
extern void ika_aica_wr(Uint32 addr, Uint32 v, int size);
extern void ika_aica_pump(int cycles);
extern void ika_aica_code_dirty(void);
extern Uint32 syChainAddHandler(Uint32 event, void (*func)(void *), Uint32 prio, void *arg);
extern Uint32 syTmrGetCount(void);

#define SOUND_MEMORY ((Uint8 *)0xA0800000)
#define SOUND_BYTES 0x800000
#define ARM7_RESET 0xA0702C00u      /* the AICA's register whose bit 0 holds the ARM7 */
#define TAG(a, b, c, d) ((Uint32)(a) | (Uint32)(b) << 8 | (Uint32)(c) << 16 | (Uint32)(d) << 24)
#define NONE 0xFFFFFFFFu

unsigned own_snd_undone;            /* what the game asked for that is not written */

/* ---- sound memory ---- */

/* a word of it: the bus gives the ARM7 its 128 cycles first */
static Uint32 peek32(Uint32 at)
{
    if (at >= SOUND_BYTES) return 0;
    ika_aica_pump(128);
    return *(volatile Uint32 *)(SOUND_MEMORY + (at & ~3u));
}

static Uint32 peek16(Uint32 at) { return (peek32(at) >> (at & 2) * 8) & 0xFFFF; }
static Uint32 peek8(Uint32 at) { return (peek32(at) >> (at & 3) * 8) & 0xFF; }

static void poke32(Uint32 at, Uint32 v)
{
    if (at >= SOUND_BYTES) return;
    *(volatile Uint32 *)(SOUND_MEMORY + (at & ~3u)) = v;
    ika_aica_code_dirty();
}

/* a byte: its word read, changed and written back */
static void poke8(Uint32 at, Uint32 v)
{
    Uint32 shift = (at & 3) * 8;

    poke32(at, (peek32(at) & ~(0xFFu << shift)) | (v & 0xFF) << shift);
}

static void copy_in(Uint32 at, const void *from, Uint32 n)
{
    Uint32 i;

    if (at >= SOUND_BYTES || n > SOUND_BYTES - at) return;
    for (i = 0; i < n; i++) SOUND_MEMORY[at + i] = ((const Uint8 *)from)[i];
    ika_aica_code_dirty();
}

/* all of it filled with the word the driver's turn counter has before the driver's first turn: 'DMPD' */
static void clear(void)
{
    Uint32 i;

    for (i = 0; i < SOUND_BYTES; i += 4) *(Uint32 *)(SOUND_MEMORY + i) = TAG('D', 'M', 'P', 'D');
    ika_aica_code_dirty();
}

static void arm7_hold(int hold)
{
    Uint32 v = ika_aica_rd(ARM7_RESET, 4);

    ika_aica_wr(ARM7_RESET, hold ? v | 1 : v & ~1u, 4);
}

/* ---- the library's state ---- */
typedef struct { Sint32 want, now, step; } LEVEL;      /* a volume, pan or speed, times 256, and its step a blank */

typedef struct {
    Sint8 number;               /* (first: the port's number is what the driver knows it by) */
    Sint8 open, shot, keeps_release;
    LEVEL vol, pan, speed;
} PORT;

typedef struct {                /* a memory block (SDMEMBLK): bytes for sound memory, what to call when they are there */
    Sint32 used, state;         /* state 2: being sent; 1: sent */
    const Uint8 *bytes;
    Sint32 size;
    SD_MEMBLK_CALLBACK_FUNC done;
    void *done_arg;
} BLOCK;
#define BLK(handle) ((BLOCK *)(handle))

enum { MIDI_PORTS = 8, SHOT_PORTS = 64, BLOCKS = 64, QUEUE = 512, LOT = 32, SEGMENTS = 64 };
enum { MAP_SEQ, MAP_PRG, MAP_DRUM, MAP_SHOT, MAP_RING, MAP_FX_PRG, MAP_FX_OUT, MAP_FX_WORK, MAPS };

typedef struct { Sint32 type, num; Uint32 at; Sint32 room, sent, size; Uint32 unused[2]; } SEGMENT;

static struct {
    int started, driver;                    /* the library is started; the driver runs */
    Uint32 records, hand_over, bank_map, buffer;    /* the driver's addresses */
    Uint8 version[3];
    Sint32 shot_slots, shots_open;
    PORT midi[MIDI_PORTS], shot[SHOT_PORTS];
    BLOCK blocks[BLOCKS];
    Uint8 queue[QUEUE][15];                 /* the commands waiting: the number, 14 bytes of arguments */
    Sint32 queued, queue_in, queue_out;
    Uint8 lot[LOT][16];                     /* the last lot handed over, as the driver's buffer has it */
    struct { Uint32 at; Sint32 size; } map[MAPS][16];
    SEGMENT segments[SEGMENTS + 1];         /* the MLT's table (the arcade's search looks one entry past its end) */
    Sint32 segment_count, segment_at, segment_left;
} snd;

/* ---- the commands ---- */

/* a command queued; SDE_ERR_PRM_OVER_RANGE's neighbour when 512 are waiting (the command is lost, as the arcade's) */
static SDE_ERR command(Uint32 number, Uint32 a0, Uint32 a1, Uint32 a2, Uint32 a3)
{
    int mask = get_imask();
    SDE_ERR err = 0;

    set_imask(15);
    if (!snd.started) {
        err = SDE_ERR_NO_INIT;
    } else if (snd.queued == QUEUE) {
        err = (SDE_ERR)0x0A000001;
    } else {
        Uint8 *c = snd.queue[snd.queue_in];
        int i;

        for (i = 0; i < 15; i++) c[i] = 0;
        c[0] = (Uint8)number, c[1] = (Uint8)a0, c[2] = (Uint8)a1, c[3] = (Uint8)a2, c[4] = (Uint8)a3;
        snd.queue_in = (snd.queue_in + 1) % QUEUE;
        syTmrGetCount();        /* (the arcade's stamps the command: the port's timer looks for a blank that is due) */
        snd.queued++;
    }
    set_imask(mask);
    return err;
}

/* the next lot handed to the driver, if it has taken the last: up to 32 commands into its buffer, an even number of
   16-byte records (the odd one out is a record of no command, with what the buffer had there), then its byte set */
static void hand_over(void)
{
    int mask = get_imask(), n, i, k;

    set_imask(15);
    if (snd.started && snd.driver && snd.queued > 0 && peek8(snd.hand_over) == 0) {
        for (n = 0; n < LOT && snd.queued > 0; n++, snd.queued--) {
            const Uint8 *c = snd.queue[snd.queue_out];

            snd.lot[n][0] = c[0];
            for (k = 0; k < 14; k++) snd.lot[n][2 + k] = c[1 + k];
            snd.queue_out = (snd.queue_out + 1) % QUEUE;
        }
        n += n & 1;
        syTmrGetCount();
        copy_in(snd.buffer, snd.lot, (Uint32)n * 16);
        syTmrGetCount();
        poke8(snd.hand_over, 1);
        for (i = 0; i < n; i++) snd.lot[i][0] = 0;
    }
    set_imask(mask);
}

SDE_ERR sdSysHostCmdBufFlush(const SDE_HOST_CMD_FLUSH_MODE mode)
{
    if (!snd.started) return SDE_ERR_NO_INIT;
    if (mode != SDE_HOST_CMD_FLUSH_MODE_FORCE_ALL) hand_over();
    else while (snd.queued > 0) hand_over();
    return 0;
}

/* ---- the fades ---- */

/* a level set, at once or reached over a time (16 units a blank); the level to tell the driver now */
static Sint32 level_set(LEVEL *l, Sint32 value, Sint32 fade_time)
{
    l->want = value << 8;
    l->step = fade_time >= 16 ? (l->want - l->now) / (fade_time >> 4) : 0;
    l->now = l->step == 0 ? l->want : l->now + l->step;
    return l->now / 256;
}

/* a blank's step; 1 when the driver is to be told the level */
static int level_step(LEVEL *l)
{
    Sint32 before = l->now;

    if (l->step == 0) return 0;
    l->now += l->step;
    if (l->step < 0 ? l->now <= l->want : l->want <= l->now) l->step = 0, l->now = l->want;
    return (before & ~0xFF) != (l->now & ~0xFF);
}

static SDE_ERR tell_speed(const PORT *p, Sint16 speed)
{
    Sint32 v = speed * 4 + 0x8000;

    return command(7, p->number, 0, v & 0xFF, v >> 8 & 0xFF);
}

/* each vertical blank: commands to the driver, then the ports' fades (what they queue goes at the next blank) */
static void blank(void *arg)
{
    int mask = get_imask(), i;

    set_imask(15);
    if (snd.started && snd.driver) {
        hand_over();
        for (i = 0; i < MIDI_PORTS; i++) {
            PORT *p = &snd.midi[i];

            if (!p->open) continue;
            if (level_step(&p->vol)) command(5, p->number, (Sint8)(p->vol.now / 256) + 0x80, 0, 0);
            if (level_step(&p->pan)) command(6, p->number, (Sint8)(p->pan.now / 256) + 0x80, 0, 0);
            if (level_step(&p->speed)) tell_speed(p, (Sint16)(p->speed.now / 256));
        }
        for (i = 0; i < SHOT_PORTS; i++) {
            PORT *p = &snd.shot[i];

            if (!p->open) continue;
            if (level_step(&p->vol)) command(0x15, p->number, (Sint8)(p->vol.now / 256) + 0x80, 0, 0);
            if (level_step(&p->pan)) command(0x16, p->number, (Sint8)(p->pan.now / 256) + 0x80, 0, 0);
        }
    }
    set_imask(mask);
}

/* ---- the start, the driver ---- */

/* the library's start (no name of Sega's is known for it): once */
SDE_ERR FUN_8c05ec34(void)
{
    static const PORT none;
    int i, k;

    if (snd.started) return (SDE_ERR)0x0D000002;
    snd.started = 1, snd.driver = 0;
    snd.queued = snd.queue_in = snd.queue_out = 0;
    snd.shots_open = 0;
    for (i = 0; i < LOT; i++)
        for (k = 0; k < 16; k++) snd.lot[i][k] = k == 0 ? 0 : 0xFF;
    for (i = 0; i < MAPS; i++)
        for (k = 0; k < 16; k++) snd.map[i][k].at = NONE, snd.map[i][k].size = -1;
    for (i = 0; i <= SEGMENTS; i++) snd.segments[i].sent = -1;
    for (i = 0; i < BLOCKS; i++) snd.blocks[i].used = 0;
    for (i = 0; i < MIDI_PORTS; i++) snd.midi[i] = none, snd.midi[i].number = (Sint8)i;
    for (i = 0; i < SHOT_PORTS; i++) snd.shot[i] = none, snd.shot[i].number = (Sint8)i, snd.shot[i].shot = 1;
    syChainAddHandler(0x900, blank, 0x60, 0);
    return 0;
}

SDE_ERR sdMemBlkCreate(SDMEMBLK *handle)
{
    int i;

    *handle = 0;
    if (!snd.started) return SDE_ERR_NO_INIT;
    for (i = 0; i < BLOCKS && snd.blocks[i].used; i++) ;
    if (i == BLOCKS) return SDE_ERR_HANDLE_NO_ENOUGH;
    snd.blocks[i].used = 1, snd.blocks[i].state = 0;
    *handle = (SDMEMBLK)&snd.blocks[i];
    return sdMemBlkSetPrm(*handle, 0, 0, 0, 0);
}

SDE_ERR sdMemBlkSetPrm(SDMEMBLK handle, const Void *src_blk_ptr, const Sint32 src_blk_sz,
                       const SD_MEMBLK_CALLBACK_FUNC callback_func, const Void *callback_first_arg)
{
    if (!snd.started) return SDE_ERR_NO_INIT;
    if (handle == 0) return SDE_ERR_HANDLE_NULL;
    if (BLK(handle)->state == 2) return SDE_ERR_MEMBLK_ALREADY_TRANSFER;
    BLK(handle)->bytes = src_blk_ptr, BLK(handle)->size = src_blk_sz;
    BLK(handle)->done = callback_func, BLK(handle)->done_arg = (void *)callback_first_arg;
    BLK(handle)->state = 0;
    return 0;
}

/* sdMemBlkDestroy, by the name the game's C has for it */
SDE_ERR FUN_8c05eeac(SDMEMBLK handle)
{
    if (!snd.started) return SDE_ERR_NO_INIT;
    if (handle == 0) return SDE_ERR_HANDLE_NULL;
    BLK(handle)->used = 0;
    return 0;
}

SDE_ERR sdMemBlkDestroyAll(void)
{
    int i;

    if (!snd.started) return SDE_ERR_NO_INIT;
    for (i = 0; i < BLOCKS; i++) snd.blocks[i].used = 0;
    return 0;
}

/* a block's bytes, n of them, to sound memory (in units of 32 bytes, as the arcade's DMA: refused otherwise); the
   block is sent and its routine called, unless that is SDD_MEMBLK_SYNC_FUNC (the caller waited: nothing to call) */
static SDE_ERR send(BLOCK *b, const Uint8 *bytes, Sint32 n, Uint32 at)
{
    if (b->state == 2) return SDE_ERR_MEMBLK_ALREADY_TRANSFER;
    b->state = 2;
    if (n & 31) return SDE_ERR_PRM_ILLEGAL_VALUE;
    syTmrGetCount();
    copy_in(at, bytes, (Uint32)n);
    syTmrGetCount();
    b->state = 1;
    if (b->done != 0 && b->done != SDD_MEMBLK_SYNC_FUNC) b->done(b->done_arg);
    return 0;
}

/* sdDrvInit, by the name the game's C has for it: the driver in the block (a header of 32 bytes: 'SDRV', its version,
   its size, then the ARM7's program) goes to the start of sound memory, filled first; the ARM7 is let go, and the
   driver waited for: its turns counted to 10, then 'EXEC' in its word */
SDE_ERR FUN_8c05df8c(SDMEMBLK handle)
{
    const Uint8 *image;
    Uint32 i, turns;

    if (handle == 0) return SDE_ERR_HANDLE_NULL;
    image = BLK(handle)->bytes;
    if (*(const Uint32 *)image != TAG('S', 'D', 'R', 'V')) return (SDE_ERR)0x09000101;
    i = (Uint32)image[64] << 24 | (Uint32)image[65] << 16 | (Uint32)image[66] << 8;
    if (image[16] != 2 || image[4] != 2 || i <= 0x24FFFFF || i >= 0x3000000) return (SDE_ERR)0x0B000002;
    arm7_hold(1);
    clear();
    send(BLK(handle), image + 32, (Sint32)(*(const Uint32 *)(image + 8) - 32), 0);
    for (i = 0; i < 3; i++) snd.version[i] = (Uint8)peek8(0x20 + i);
    peek32(0xC0);
    snd.records = peek32(0xC4);
    snd.hand_over = peek32(0xC8);
    snd.bank_map = peek32(0xCC);
    snd.buffer = peek32(0xD0);
    peek32(0xD4);
    snd.shot_slots = 8;
    arm7_hold(0);
    snd.driver = 1;
    do turns = peek32(snd.hand_over + 0x18); while (turns == TAG('D', 'M', 'P', 'D'));
    do turns = peek32(snd.hand_over + 0x18); while (turns < 10);
    while (peek32(0xF8) != TAG('E', 'X', 'E', 'C')) ;
    return 0;
}

/* sdSysFinish, by the name the game's C has for it */
SDE_ERR FUN_8c064548(void)
{
    Uint32 i;

    if (!snd.started) return SDE_ERR_NO_INIT;
    if (snd.driver) sdSysHostCmdBufFlush(SDE_HOST_CMD_FLUSH_MODE_FORCE_ALL);
    arm7_hold(1);
    clear();
    snd.started = snd.driver = 0;
    return 0;
}

/* ---- the banks ---- */

/* where a kind of bank's entries are in the driver's map, and how many numbers it has (the drums: two to give
   room to, sixteen to ask about); -1 for a kind there is none of */
static int map_of(SDE_DATA_TYPE type, Uint32 *in_map, Sint32 *most, int asking)
{
    switch (type) {
    case SDE_DATA_TYPE_MIDI_SEQ_BANK: *in_map = 0x000, *most = 16; return MAP_SEQ;
    case SDE_DATA_TYPE_MIDI_PRG_BANK: *in_map = 0x080, *most = 16; return MAP_PRG;
    case SDE_DATA_TYPE_MIDI_DRM_BANK: *in_map = 0x290, *most = asking ? 16 : 2; return MAP_DRUM;
    case SDE_DATA_TYPE_SHOT_BANK:     *in_map = 0x100, *most = 16; return MAP_SHOT;
    case SDE_DATA_TYPE_PSTM_RING_BUF: *in_map = 0x180, *most = 16; return MAP_RING;
    case SDE_DATA_TYPE_FX_PRG_BANK:   *in_map = 0x200, *most = 1; return MAP_FX_PRG;
    case SDE_DATA_TYPE_FX_OUT_BANK:   *in_map = 0x280, *most = 1; return MAP_FX_OUT;
    case SDE_DATA_TYPE_FX_PRG_WRK:    *in_map = 0x288, *most = 1; return MAP_FX_WORK;
    }
    return -1;
}

/* a bank's room in sound memory, told to the driver */
static SDE_ERR room_give(SDE_DATA_TYPE type, Sint32 num, Uint32 at, Sint32 size)
{
    Uint32 in_map;
    Sint32 most;
    int m = map_of(type, &in_map, &most, 0);

    if (m < 0) return SDE_ERR_BANK_ILLEGAL_TYPE;
    if (num < 0 || num >= most) return SDE_ERR_BANK_ILLEGAL_NUM;
    poke32(snd.bank_map + in_map + (Uint32)num * 8, at);
    poke32(snd.bank_map + in_map + (Uint32)num * 8 + 4, (Uint32)size);
    snd.map[m][num].at = at, snd.map[m][num].size = size;
    return 0;
}

static SDE_ERR room_of(SDE_DATA_TYPE type, Sint32 num, Uint32 *at, Sint32 *size)
{
    Uint32 in_map;
    Sint32 most;
    int m = map_of(type, &in_map, &most, 1);

    if (m < 0) return SDE_ERR_BANK_ILLEGAL_TYPE;
    if (num < 0 || num >= most) return SDE_ERR_BANK_ILLEGAL_NUM;
    *at = snd.map[m][num].at, *size = snd.map[m][num].size;
    return 0;
}

/* a bank starts with its kind's four letters, a version byte of 2, and its size in the third word */
static int is_bank(const Uint8 *p)
{
    Uint32 w = *(const Uint32 *)p;

    return p[4] == 2 && (w == SDE_DATA_TYPE_FX_OUT_BANK || w == SDE_DATA_TYPE_FX_PRG_BANK || w == SDE_DATA_TYPE_MIDI_DRM_BANK
                         || w == SDE_DATA_TYPE_MIDI_PRG_BANK || w == SDE_DATA_TYPE_MIDI_SEQ_BANK || w == SDE_DATA_TYPE_SHOT_BANK);
}

/* sdBankDownload, by the name the game's C has for it: the block's bank to the room its kind and number have. The
   caller's wait then served the driver once: commands go over */
SDE_ERR FUN_8c05d478(SDMEMBLK handle, SDE_DATA_TYPE bank_type, Sint8 bank_num)
{
    const Uint8 *bank;
    Uint32 at;
    Sint32 room;
    SDE_ERR err;

    if (!snd.started) return SDE_ERR_NO_INIT;
    if (handle == 0) return SDE_ERR_HANDLE_NULL;
    bank = BLK(handle)->bytes;
    err = room_of(bank_type, bank_num, &at, &room);
    if (err) return err;
    if (at == 0 || room <= 0) return SDE_ERR_BANK_NO_MAPPING;
    if (*(const Uint32 *)bank != (Uint32)bank_type) return SDE_ERR_BANK_ILLEGAL_TYPE;
    if (bank[4] != 2 || *(const Sint32 *)(bank + 8) > room) return SDE_ERR_BANK_ILLEGAL_VER;
    err = send(BLK(handle), bank, BLK(handle)->size, at);
    if (err == 0 && BLK(handle)->done == SDD_MEMBLK_SYNC_FUNC) hand_over();
    return err;
}

/* the MLT's next segment with bytes to send, from segment_at on; 0 when there is none */
static int segment_next(void)
{
    for (; snd.segment_at <= snd.segment_count; snd.segment_at++) {
        const SEGMENT *s = &snd.segments[snd.segment_at];

        if (s->sent > 0) {
            snd.segment_left = s->size;
            return snd.segment_count > snd.segment_at;
        }
    }
    return 0;
}

/* sdMltDownload, by the name the game's C has for it. An MLT is the sound memory's layout and its first contents: a
   header ('SMLT', a count), a table of segments of 32 bytes (a bank's kind and number, its room's address and size,
   whether bytes follow for it and how many), then those bytes, segment after segment: each a bank, which goes to its
   room in units of 32 bytes */
SDE_ERR FUN_8c061180(SDMEMBLK handle)
{
    const Uint8 *p;
    Sint32 left, i;
    SDE_ERR err;

    if (handle == 0) return SDE_ERR_HANDLE_NULL;
    p = BLK(handle)->bytes, left = BLK(handle)->size;
    if (*(const Uint32 *)p != TAG('S', 'M', 'L', 'T')) {
        own_snd_undone++;       /* an MLT's later part by itself */
        return SDE_ERR_PRM_ILLEGAL_VALUE;
    }
    snd.segment_count = *(const Sint32 *)(p + 8);
    if (snd.segment_count > SEGMENTS) return SDE_ERR_PRM_OVER_RANGE;
    for (i = 0; i < snd.segment_count * 32; i++) ((Uint8 *)snd.segments)[i] = p[32 + i];
    for (i = 0; i < snd.segment_count; i++) {
        const SEGMENT *s = &snd.segments[i];

        if (s->room >= 0 && (err = room_give((SDE_DATA_TYPE)s->type, s->num, s->at, s->room)) != 0) return err;
    }
    left -= snd.segment_count * 32 + 32;
    p += snd.segment_count * 32 + 32;
    snd.segment_at = 0;
    if (left <= 0) return 0;
    BLK(handle)->state = 2;
    for (i = segment_next(); i; snd.segment_at++, i = segment_next()) {
        const SEGMENT *s = &snd.segments[snd.segment_at];
        Sint32 n = left < snd.segment_left ? left : snd.segment_left, room, size;
        Uint32 at;

        if (!is_bank(p)) {
            own_snd_undone++;   /* a segment that is not a bank from its start */
            return SDE_ERR_BANK_ILLEGAL_TYPE;
        }
        room_of((SDE_DATA_TYPE)s->type, s->num, &at, &room);
        size = *(const Sint32 *)(p + 8);
        if (room < size) return SDE_ERR_BANK_ILLEGAL_SZ;
        if (size > n) size = n;
        size = (size + 31) & ~31;
        syTmrGetCount();
        copy_in(at, p, (Uint32)size);
        syTmrGetCount();
        if (size < n) {
            own_snd_undone++;   /* a segment longer than its bank */
            return SDE_ERR_BANK_ILLEGAL_SZ;
        }
        p += n, left -= n;
        if (left <= 0) break;
    }
    BLK(handle)->state = 1;
    return 0;
}

/* ---- sounds as a whole ---- */

SDE_ERR sdSysSetSlotNum(const Sint32 midi_slot_num, const Sint32 shot_slot_num, const Sint32 pstm_slot_num)
{
    SDE_ERR err;

    if (!snd.started || !snd.driver) return SDE_ERR_NO_INIT;
    if (midi_slot_num < 0 || midi_slot_num > 64 || shot_slot_num < 0 || shot_slot_num > 64 || pstm_slot_num < 0
        || pstm_slot_num > 16 || midi_slot_num + shot_slot_num + pstm_slot_num > 64) return SDE_ERR_PRM_OVER_RANGE;
    err = command(0x8D, (Uint32)midi_slot_num, (Uint32)shot_slot_num, (Uint32)pstm_slot_num, 0);
    if (err == 0) snd.shot_slots = shot_slot_num;
    return err;
}

SDE_ERR sdSndSetFxPrg(const Sint8 new_fx_prg_num, const Sint8 new_fx_out_num)
{
    SDE_ERR err;

    if (new_fx_prg_num < 0 || new_fx_out_num < 0) return SDE_ERR_PRM_OVER_RANGE;
    err = command(0x84, (Uint8)new_fx_prg_num, 0, 0, 0);
    return err ? err : command(0x82, (Uint8)new_fx_out_num, 0, 0, 0);
}

SDE_ERR sdSndClearFxPrg(void) { return command(0x85, 0, 0, 0, 0); }
SDE_ERR sdSndSetMasterVol(const Sint8 vol) { return command(0x81, (Uint8)(vol << 4), 0, 0, 0); }

SDE_ERR sdSndSetPanMode(const SDE_PAN_MODE pan_mode)
{
    if (pan_mode != SDE_PAN_MODE_MONO && pan_mode != SDE_PAN_MODE_STEREO) return SDE_ERR_PRM_OVER_RANGE;
    return command(0x8A, pan_mode == SDE_PAN_MODE_MONO ? 0xFF : 0, 0, 0, 0);
}

SDE_ERR sdSndStopAll(void) { return command(0x80, 1, 1, 1, 1); }
SDE_ERR sdPstmCloseAll(void) { return snd.started ? 0 : SDE_ERR_NO_INIT; }

/* ---- the ports ---- */

static SDE_ERR port_open(PORT *pool, int n, SDHANDLE *handle)
{
    static const LEVEL level;
    int i;

    for (i = 0; i < n && pool[i].open; i++) ;
    if (i == n) {
        *handle = 0;
        return SDE_ERR_HANDLE_NO_ENOUGH;
    }
    pool[i].open = 1, pool[i].keeps_release = 1;
    pool[i].vol = pool[i].pan = pool[i].speed = level;
    *handle = (SDHANDLE)&pool[i];
    return 0;
}

/* a port's state as the driver has it, field by field in the arcade's order (the ARM7 runs between them): the flags
   are the driver's (bit 0: playing) with the fades under way added */
static Uint32 port_flags(const PORT *p, Uint32 record)
{
    Uint32 flags = peek8(record);

    flags = p->vol.step ? flags | SDD_PORT_FLG_CHG_VOL : flags & ~SDD_PORT_FLG_CHG_VOL;
    flags = p->pan.step ? flags | SDD_PORT_FLG_CHG_PAN : flags & ~SDD_PORT_FLG_CHG_PAN;
    flags = p->speed.step ? flags | SDD_PORT_FLG_CHG_SPEED : flags & ~SDD_PORT_FLG_CHG_SPEED;
    return flags & ~SDD_PORT_FLG_CHG_PITCH;
}

SDE_ERR sdMidiOpen(SDMIDI *handle)
{
    if (!snd.started) return SDE_ERR_NO_INIT;
    if (handle == 0) return SDE_ERR_HANDLE_NULL;
    return port_open(snd.midi, MIDI_PORTS, handle);
}

SDE_ERR sdMidiGetStat(const SDMIDI handle, SDS_MIDI_STAT *midi_stat)
{
    const PORT *p = (const PORT *)handle;
    Uint32 record, err;

    if (!snd.started) return SDE_ERR_NO_INIT;
    if (handle == 0) return SDE_ERR_HANDLE_NULL;
    if (midi_stat == 0) return SDE_ERR_PTR_NULL;
    record = snd.records + (Uint32)p->number * 0x40;
    midi_stat->rsv = 0;
    err = peek16(record + 2);
    if (snd.version[0] == 2 && snd.version[1] <= 80 && snd.version[2] <= 1) err = (err & ~0x200u) | (err & 2) << 8;
    midi_stat->m_Err = err & ~2u;
    midi_stat->m_Flg = port_flags(p, record);
    midi_stat->m_Vol = (Sint8)(peek8(record + 4) - 0x80);
    midi_stat->m_Pan = (Sint8)(peek8(record + 6) - 0x80);
    midi_stat->m_Pitch = (Sint16)(peek32(record + 0x10) - 0x8000);
    midi_stat->m_SeqSpeed = (Sint16)(peek32(record + 0x14) - 0x8000);
    midi_stat->m_FxInLev = (Sint8)(peek8(record + 9) - 0x80);
    midi_stat->m_DrctLev = (Sint8)(peek8(record + 0xB) - 0x80);
    midi_stat->m_SeqCurAdr = (Sint32)peek32(record + 0x1C);
    midi_stat->m_SeqTotalBeatTime = peek32(record + 0x20);
    return 0;
}

SDE_ERR sdMidiSeqPlay(SDMIDI handle, const Sint8 bank_num, const Sint8 data_num, const Sint8 priority)
{
    Uint32 at;
    Sint32 room;
    SDE_ERR err;

    if (!snd.started) return SDE_ERR_NO_INIT;
    if (handle == 0) return SDE_ERR_HANDLE_NULL;
    if (bank_num < 0 || data_num < 0 || priority < 0 || priority > 31) return SDE_ERR_PRM_OVER_RANGE;
    err = room_of(SDE_DATA_TYPE_MIDI_SEQ_BANK, bank_num, &at, &room);
    if (err) return err;
    if (at == 0 || room == 0) return SDE_ERR_BANK_NO_MAPPING;
    return command(1, ((PORT *)handle)->number, bank_num, data_num, priority << 3);
}

static SDE_ERR port_command(SDHANDLE handle, Uint32 number, Uint32 a1)
{
    if (!snd.started) return SDE_ERR_NO_INIT;
    if (handle == 0) return SDE_ERR_HANDLE_NULL;
    return command(number, ((PORT *)handle)->number, a1, 0, 0);
}

SDE_ERR sdMidiSeqStop(SDMIDI handle) { return port_command(handle, 2, handle && !((PORT *)handle)->keeps_release); }
SDE_ERR sdMidiSeqPause(SDMIDI handle) { return port_command(handle, 3, handle && !((PORT *)handle)->keeps_release); }
SDE_ERR sdMidiSeqContinue(SDMIDI handle) { return port_command(handle, 4, 0); }
SDE_ERR sdMidiSeqStopAll(void) { return command(15, 0, 0, 0, 0); }
SDE_ERR sdMidiSetFxInLev(SDMIDI handle, const Sint8 fx_lev) { return port_command(handle, 10, (Uint8)(fx_lev + 0x80)); }

SDE_ERR sdMidiSeqSetSpeed(SDMIDI handle, const Sint16 speed, const Sint32 fade_time)
{
    PORT *p = (PORT *)handle;

    if (!snd.started) return SDE_ERR_NO_INIT;
    if (handle == 0) return SDE_ERR_HANDLE_NULL;
    if (fade_time < 0) {
        p->speed.want = speed << 8;
        return SDE_ERR_PRM_OVER_RANGE;
    }
    return tell_speed(p, (Sint16)level_set(&p->speed, speed, fade_time));
}

static SDE_ERR port_level(SDHANDLE handle, int pan, Sint8 value, Sint32 fade_time)
{
    PORT *p = (PORT *)handle;
    LEVEL *l;

    if (!snd.started) return SDE_ERR_NO_INIT;
    if (handle == 0) return SDE_ERR_HANDLE_NULL;
    l = pan ? &p->pan : &p->vol;
    if (fade_time < 0) {
        l->want = value << 8;
        return SDE_ERR_PRM_OVER_RANGE;
    }
    return command((p->shot ? 0x15 : 5) + (pan ? 1 : 0), p->number, (Sint8)level_set(l, value, fade_time) + 0x80, 0, 0);
}

static SDE_ERR port_release(SDHANDLE handle, SDE_PORT_RELEASE_MODE mode)
{
    if (!snd.started) return SDE_ERR_NO_INIT;
    if (handle == 0) return SDE_ERR_HANDLE_NULL;
    if (mode != SDE_PORT_RELEASE_MODE_ENABLE && mode != SDE_PORT_RELEASE_MODE_DISABLE) return SDE_ERR_PRM_ILLEGAL_VALUE;
    ((PORT *)handle)->keeps_release = mode == SDE_PORT_RELEASE_MODE_ENABLE;
    return 0;
}

/* sdMidiSetPan, sdMidiSetReleaseMode, sdMidiSetVol, by the names the game's C has for them */
SDE_ERR FUN_8c060fb4(SDMIDI handle, Sint8 pan, Sint32 fade_time) { return port_level(handle, 1, pan, fade_time); }
SDE_ERR FUN_8c061068(SDMIDI handle, SDE_PORT_RELEASE_MODE release_mode) { return port_release(handle, release_mode); }
SDE_ERR FUN_8c0610cc(SDMIDI handle, Sint8 vol, Sint32 fade_time) { return port_level(handle, 0, vol, fade_time); }

/* a port closed: its sound stopped, the driver's parameters for it as they began */
static SDE_ERR port_close(PORT *p)
{
    command(p->shot ? 0x12 : 2, p->number, !p->keeps_release, 0, 0);
    command(p->shot ? 0x1E : 0xE, p->number, 0, 0, 0);
    p->open = 0;
    if (p->shot) snd.shots_open--;
    return 0;
}

SDE_ERR sdMidiClose(SDMIDI handle)
{
    if (!snd.started) return SDE_ERR_NO_INIT;
    if (handle == 0) return SDE_ERR_HANDLE_NULL;
    return port_close((PORT *)handle);
}

SDE_ERR sdMidiCloseAll(void)
{
    int i;

    if (!snd.started) return SDE_ERR_NO_INIT;
    for (i = 0; i < MIDI_PORTS; i++)
        if (snd.midi[i].open) port_close(&snd.midi[i]);
    return 0;
}

SDE_ERR sdShotOpen(SDSHOT *handle)
{
    SDE_ERR err;

    if (!snd.started) return SDE_ERR_NO_INIT;
    if (handle == 0) return SDE_ERR_HANDLE_NULL;
    if (snd.shots_open == snd.shot_slots) return SDE_ERR_MODULE_SLOT_NO_ENOUGH;
    err = port_open(snd.shot, SHOT_PORTS, handle);
    if (err == 0) snd.shots_open++;
    return err;
}

SDE_ERR sdShotGetStat(const SDSHOT handle, SDS_SHOT_STAT *shot_stat)
{
    const PORT *p = (const PORT *)handle;
    Uint32 record;

    if (!snd.started) return SDE_ERR_NO_INIT;
    if (handle == 0) return SDE_ERR_HANDLE_NULL;
    if (shot_stat == 0) return SDE_ERR_PTR_NULL;
    record = snd.records + (Uint32)(MIDI_PORTS + p->number) * 0x40;
    shot_stat->rsv = 0;
    shot_stat->rsv2 = 0;
    shot_stat->m_Err = peek16(record + 2);
    shot_stat->m_Flg = port_flags(p, record);
    shot_stat->m_Vol = (Sint8)(peek8(record + 5) - 0x80);
    shot_stat->m_Pan = (Sint8)(peek8(record + 7) - 0x80);
    shot_stat->m_Pitch = (Sint16)(peek32(record + 0x10) - 0x8000);
    shot_stat->m_FxInLev = (Sint8)(peek8(record + 0xA) - 0x80);
    shot_stat->m_DrctLev = (Sint8)(peek8(record + 0xC) - 0x80);
    shot_stat->m_CurAdr = 0;
    shot_stat->m_TotalSmpFrame = peek32(record + 0x20);
    return 0;
}

SDE_ERR sdShotPlay(SDSHOT handle, const Sint8 bank_num, const Sint8 data_num, const Sint8 priority)
{
    Uint32 at;
    Sint32 room;
    SDE_ERR err;

    if (!snd.started) return SDE_ERR_NO_INIT;
    if (handle == 0) return SDE_ERR_HANDLE_NULL;
    if (bank_num < 0 || data_num < 0 || priority < 0 || priority > 31) return SDE_ERR_PRM_OVER_RANGE;
    err = room_of(SDE_DATA_TYPE_SHOT_BANK, bank_num, &at, &room);
    if (err) return err;
    if (at == 0 || room == 0) return SDE_ERR_BANK_NO_MAPPING;
    return command(0x11, ((PORT *)handle)->number, bank_num, data_num, priority << 3);
}

SDE_ERR sdShotStop(SDSHOT handle) { return port_command(handle, 0x12, handle && !((PORT *)handle)->keeps_release); }
SDE_ERR sdShotStopAll(void) { return command(0x1F, 0, 0, 0, 0); }
SDE_ERR sdShotSetFxInLev(SDSHOT handle, const Sint8 fx_lev) { return port_command(handle, 0x1A, (Uint8)(fx_lev + 0x80)); }

/* sdShotSetPan, sdShotSetReleaseMode, sdShotSetVol, by the names the game's C has for them */
SDE_ERR FUN_8c063a58(SDSHOT handle, Sint8 pan, Sint32 fade_time) { return port_level(handle, 1, pan, fade_time); }
SDE_ERR FUN_8c063b0c(SDSHOT handle, SDE_PORT_RELEASE_MODE release_mode) { return port_release(handle, release_mode); }
SDE_ERR FUN_8c063b70(SDSHOT handle, Sint8 vol, Sint32 fade_time) { return port_level(handle, 0, vol, fade_time); }

SDE_ERR sdShotClose(SDSHOT handle)
{
    if (!snd.started) return SDE_ERR_NO_INIT;
    if (handle == 0) return SDE_ERR_HANDLE_NULL;
    return port_close((PORT *)handle);
}

SDE_ERR sdShotCloseAll(void)
{
    int i;

    if (!snd.started) return SDE_ERR_NO_INIT;
    for (i = 0; i < SHOT_PORTS; i++)
        if (snd.shot[i].open) port_close(&snd.shot[i]);
    return 0;
}
