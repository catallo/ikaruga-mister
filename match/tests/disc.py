"""tests for match/src/disc.c (tools/difftest.py; match/GUIDE.md says how they are written)"""

DISC_FILE, DISC_BUF, DISC_SIZE = 0x8C17598C, 0x8C175990, 0x8C175994
STACK = 0x8CFF0000          # tools/difftest.py: the stack pointer at the call

SIGS = {
    # Sega's file library (sg_gd.h; on the NAOMI through sg_rm.h)
    'gdFsOpen': 'pp>p', 'gdFsClose': 'p', 'gdFsGetFileSize': 'pp>i', 'gdFsRead': 'pip>i', 'gdFsReqRd32': 'pip>i',
}


def disc_read_start(t):
    """two ways. With its calls only noted: a read already open (1), or a file of some size (0). With its calls
    run: Sega's own gdFsOpen finds no file in the bare image, so -1. Not reached: no memory (syMalloc never
    fails here)."""
    t.shallow = t.u32(0, 3) != 0
    t.poke32(DISC_FILE, t.rng.choice((0, 0, 0, 0x8C320000)))
    t.poke32(DISC_BUF, t.rng.getrandbits(32))
    t.poke32(DISC_SIZE, t.rng.choice((0, 1, 0x7FF, 0x800, 0x801, t.u32(0, 0x300000), t.u32(0, 0x300000))))
    t.ret = 'r0'
    return [t.bytes(b'SYSDAT.BIN\0')]


def disc_read(t):
    """two ways, as above: the file read (gdFsGetFileSize's stand-in writes nothing, so the size it would give is
    put where the routine keeps it: its one local, under the five words it saves), or not found (0). Not
    reached: no memory."""
    t.shallow = t.u32(0, 3) != 0
    t.poke32(STACK - 24, t.rng.choice((0, 1, 0x7FF, 0x800, 0x801, t.u32(0, 0x300000), t.u32(0, 0x300000))))
    t.ret = 'r0'
    return [t.bytes(b'MANATEE.DRV\0'), t.rng.choice((0, t.buf(4), t.buf(4)))]
