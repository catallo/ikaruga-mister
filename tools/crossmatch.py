"""crossmatch.py [OUT.tsv] : which of the test program's routines are routines the game's program has too.

The disc's image holds two programs, both loaded at 8C020000: the game (work/main.bin) and the test program
(work/test.bin, the "GAME TEST MENU" the NAOMI's BIOS runs for its GAME TEST MODE). Both were linked from the same
libraries (and some of the game's own modules), so a routine they share has the same instructions in both; only what
depends on where things lie differs: the 4-byte constants its pc-relative loads fetch (addresses), and a bsr's
distance. Each routine of each program (work/ghidra_out/functions.tsv, work/ghidra_out_test/functions.tsv) is reduced
to its bytes with those masked, and the test program's routines are looked up among the game's.

Written: OUT.tsv (default work/crossmatch_test.tsv), a line a routine of the test program: its address, its size, and
the game's routine it is (address and name), "?" with the candidates when several of the game's are the same bytes,
or "-" when the game has none: the test program's own.
"""
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
BASE = 0x8C020000


# names the library match gives wrongly (a stub of a few instructions is the same bytes as many others)
FIX = {0x8C04A620: 'strcmp'}        # a jump to _slow_strcmp1; the match called it mwPlyPreInitSofdec
# the test program's own build of a board routine, by the name the port's own board gives the game's (own_board.c):
# 8C049DA0 is the board's first read (the game's 8C0744AC), built with other options
FIX[0x8C049DA0] = 'FUN_8c0744ac'
# one routine in the image for two of the library's (the same bytes): the text draws textured quads, so it is the
# textured one the port's own library must be asked for (its two are not the same)
FIX[0x8C03E124] = 'njDrawTexture2DExStart'


def functions(path):
    out = []
    for line in path.read_text().splitlines():
        if line.startswith('#'):
            continue
        p = line.split('\t')
        a, size = int(p[0], 16), int(p[1])
        if a >= BASE + 0x1000 and size >= 2:
            out.append((a, size, p[2]))
    return out


def masked(b, a, size):
    """the routine's bytes, the constants of its pc-relative long loads and its bsr distances zeroed"""
    o = a - BASE
    code = bytearray(b[o:o + size])
    pool = set()
    for i in range(0, size - 1, 2):
        w = struct.unpack_from('<H', code, i)[0]
        if w & 0xF000 == 0xD000:                       # mov.l @(disp,pc),rn
            t = ((a + i) & ~3) + 4 + (w & 0xFF) * 4 - a
            if 0 <= t <= size - 4:
                pool.add(t)
        elif w & 0xFF00 == 0xC700:                     # mova @(disp,pc),r0: an address made, not fetched
            pass
    for i in range(0, size - 1, 2):
        if any(t <= i < t + 4 for t in pool):
            continue
        w = struct.unpack_from('<H', code, i)[0]
        if w & 0xF000 == 0xB000:                       # bsr
            struct.pack_into('<H', code, i, 0xB000)
    for t in pool:
        code[t:t + 4] = b'\0\0\0\0'
    return bytes(code)


def pools(b, a, size):
    """the 4-byte constants the routine's pc-relative loads fetch, in the order of their places"""
    o = a - BASE
    out = set()
    for i in range(0, size - 1, 2):
        w = struct.unpack_from('<H', b, o + i)[0]
        if w & 0xF000 == 0xD000:
            t = ((a + i) & ~3) + 4 + (w & 0xFF) * 4 - a
            if t >= 0 and o + t + 4 <= len(b):           # (the constants often lie after the routine's last instruction)
                out.add(t)
    return [struct.unpack_from('<I', b, o + t)[0] for t in sorted(out)]


def main():
    out = Path(sys.argv[1]) if len(sys.argv) > 1 else ROOT / 'work/crossmatch_test.tsv'
    game = (ROOT / 'work/main.bin').read_bytes()
    test = (ROOT / 'work/test.bin').read_bytes()
    names, data_names = {}, {}
    for f in [ROOT / 'names_sdk.tsv', ROOT / 'names_cwrt.tsv', ROOT / 'names_game.tsv',
              *sorted((ROOT / 'match/names').glob('*.tsv'))]:
        for line in f.read_text().splitlines():
            p = line.split('\t')
            if not line.startswith('#') and len(p) >= 3:
                try:
                    (names if p[2] == 'func' else data_names)[int(p[0], 16)] = p[1]
                except ValueError:
                    pass
    by_sig = {}
    for a, size, n in functions(ROOT / 'work/ghidra_out/functions.tsv'):
        by_sig.setdefault(masked(game, a, size), []).append((a, names.get(a, n)))
    rows, same, several, own, own_bytes = [], 0, 0, 0, 0
    data_pairs = {}
    for a, size, n in functions(ROOT / 'work/ghidra_out_test/functions.tsv'):
        hit = by_sig.get(masked(test, a, size))
        if not hit:
            rows.append((a, size, '-', n))
            own += 1
            own_bytes += size
        elif len(hit) == 1:
            rows.append((a, size, '%08X' % hit[0][0], hit[0][1]))
            same += 1
            # the same routine in both: its constants pair off, the game's address with the test program's
            for gv, tv in zip(pools(game, hit[0][0], size), pools(test, a, size)):
                if gv in data_names and BASE <= tv < 0x8E000000:
                    data_pairs.setdefault(tv, set()).add(data_names[gv])
        else:
            rows.append((a, size, '?', ' '.join('%08X:%s' % h for h in hit[:6])))
            several += 1
    out.write_text('# the test program\'s routine\tsize\tthe game\'s routine (- none, ? several)\tname\n' +
                   ''.join('%08X\t%d\t%s\t%s\n' % r for r in rows))
    # names_test.tsv: the test program's names (tools/prog.py): the game's name for a routine the two share, else the
    # name Sega's libraries give it (work/libmatch_mw_test.tsv, its leading underscore off); its own have none yet
    lib = {}
    for line in (ROOT / 'work/libmatch_mw_test.tsv').read_text().splitlines():
        p = line.split('\t')
        if not line.startswith('#') and len(p) >= 4 and p[2] in ('func', 'text'):
            lib.setdefault(int(p[0], 16), p[3][1:] if p[3].startswith('_') else p[3])
    kinds = {}
    for line in (ROOT / 'work/libmatch_mw_test.tsv').read_text().splitlines():
        p = line.split('\t')
        if not line.startswith('#') and len(p) >= 4:
            kinds[p[2]] = kinds.get(p[2], 0) + 1
    named, taken = [], set()
    for fa, fn in sorted(FIX.items()):
        taken.add(fn)
        named.append('%08X\t%s\tfunc\tput right by hand (tools/crossmatch.py, FIX)\n' % (fa, fn))
    for a, size, g, n in rows:
        if a in FIX:
            continue
        if g not in ('-', '?') and not n.startswith('FUN_'):
            name, why = n, 'the game\'s %s' % g
        elif g not in ('-', '?'):
            # a routine of the game's with no name: by the game's address, as the port's own files define some
            name, why = 'FUN_%s' % g.lower(), 'the game\'s %s' % g
        elif a in lib or (not n.startswith('FUN_') and g in ('-', '?')):
            name, why = lib.get(a, n.lstrip('_')), 'Sega\'s library (not the game\'s copy)' if g == '-' else 'Sega\'s library'
        else:
            continue
        if name in taken:
            continue
        taken.add(name)
        named.append('%08X\t%s\tfunc\t%s\n' % (a, name, why))
        # and by the game's address, as the port's own files name some of what they define (FUN_8c073732 ...): the
        # port's glue then gives the test program's call the routine the game's has
        if g not in ('-', '?'):
            byaddr = 'FUN_%s' % g.lower()
            if byaddr != name and byaddr not in taken:
                taken.add(byaddr)
                named.append('%08X\t%s\tfunc\tthe game\'s %s, by its address\n' % (a, byaddr, g))
    ndata = 0
    for tv in sorted(data_pairs):
        if len(data_pairs[tv]) == 1:
            name = next(iter(data_pairs[tv]))
            if name not in taken:
                taken.add(name)
                named.append('%08X\t%s\tdata\tthe game\'s variable of that name (the shared routines\' constants)\n' % (tv, name))
                ndata += 1
    # pointers_test.tsv: the image's words that are addresses of its code, as pointers.tsv has the game's
    code0, code1 = BASE + 0x10E8, BASE + 0x32760
    ptr = []
    for o in range(0x32760, 0x3EA48, 4):
        v = struct.unpack_from('<I', test, o)[0]
        if code0 <= v < code1 and v % 2 == 0:
            ptr.append('%08X\t%08X\tdata\tprog\n' % (BASE + o, v))
    (ROOT / 'pointers_test.tsv').write_text('# address\tvalue\tin\tto (the test program\'s data words that point at its code)\n' + ''.join(ptr))
    print(f'pointers_test.tsv: {len(ptr)} code pointers in the data; {ndata} variables named by the shared routines')
    (ROOT / 'names_test.tsv').write_text('# the test program\'s routines by name (tools/crossmatch.py makes this file)\n' + ''.join(named))
    print(f'names_test.tsv: {len(named)} names (the library match\'s kinds: {kinds})')
    print(f'{len(rows)} routines in the test program: {same} are one of the game\'s, {several} are the same bytes as '
          f'several of the game\'s, {own} are its own ({own_bytes} bytes)')
    print(out)


if __name__ == '__main__':
    main()
