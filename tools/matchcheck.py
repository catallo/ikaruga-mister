"""matchcheck.py [--accept] : compile match/src/*.c with CodeWarrior and grade every routine against the game.

For each function of each object (its address is its name's, from names_game.tsv, names_sdk.tsv, names_cwrt.tsv):

  match   every byte of the routine and its constant pool is the game's, with each relocation filled in from the
          names files: so the names it refers to are checked too. A name not in the files is left open, and the
          address the game has there is proposed for it.
  near    not the same bytes, but the same instructions in every basic block, once what the compiler alone decides
          is put aside: the order of instructions inside a block, nops, bt/bf against bt/s and bf/s, and how a
          constant gets into a register (mov #imm, a pool word, or built by mov #imm, or #imm,r0 and shifts left,
          as the game's compiler builds many and ours none: NOTES.md, "what made it"), an extu/exts Rn,Rn done twice (ours does
          in byte comparisons; the game has none in 5,400), and a load with post-increment against the plain load
          and an add. The C is very likely right and waits for the game's compiler. Not a proof: an order can
          matter.
  diff    anything else, with how alike the two are (0-100).

Written: match/PROGRESS.md (the report), match/status.tsv (each routine's grade: the baseline), build/main.bin
(the program with every fully linked match laid over a zeroed copy of its place: it must come out as work/main.bin).
A routine graded lower than in match/status.tsv is a regression: the run fails and the baseline stays, unless
--accept. tools/objdis.py OBJ name=ADDR shows one routine beside the game's.
"""
import difflib
import hashlib
import re
import struct
import subprocess
import sys
from collections import Counter
from pathlib import Path

from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / 'tools'))
import prog  # noqa: E402  (the game's program, or with IKA_PROG=test the test program)

BASE = 0x8C020000
GAME0, GAME1 = prog.OWN                     # the program's own code: Treasure's
RANK = {'match': 3, 'near': 2, 'diff': 1, 'error': 0}
game = prog.IMAGE.read_bytes()


_TRACKED = None


def kept(paths):
    """the paths, or with CHECK_TRACKED=1 in the environment only those git knows (committed or staged): so the
    whole check can run while new files are still being written beside it"""
    global _TRACKED
    import os
    if not os.environ.get('CHECK_TRACKED'):
        return list(paths)
    if _TRACKED is None:
        import subprocess
        out = subprocess.run(['git', 'ls-files', prog.MATCH.name], cwd=ROOT, capture_output=True, text=True).stdout
        _TRACKED = {(ROOT / p).resolve() for p in out.split()}
    return [p for p in paths if Path(p).resolve() in _TRACKED]


def load_names():
    names = {}
    for f in [*prog.NAMES, *kept(sorted((prog.MATCH / 'names').glob('*.tsv')))]:
        for line in f.read_text().splitlines():
            p = line.split('\t')
            if line.startswith('#') or len(p) < 2:
                continue
            try:
                names[p[1]] = int(p[0], 16)
            except ValueError:
                pass
    return names


def load_functions():
    out = {}
    for line in (prog.GHIDRA / 'functions.tsv').read_text().splitlines():
        if not line.startswith('#'):
            a, s = line.split('\t')[:2]
            out[int(a, 16)] = int(s)
    return out


ONLY = None      # --file NAME.c: only this source (and nothing written but its object)


def compile_all():
    """obj for each source, rebuilt unless it was made from exactly this source, these headers, options and
    wrapper (a hash of their contents beside the object: file times can mislead, and an object from an older
    source would be tested as if it were the new one)"""
    objdir = prog.OBJDIR
    objdir.mkdir(parents=True, exist_ok=True)
    deps = sorted([h for d in prog.INCLUDES for h in d.glob('*.h')] + [ROOT / 'match/cflags.txt', ROOT / 'tools/cw.sh'])
    dh = hashlib.sha1()
    for d in deps:
        dh.update(d.name.encode() + b'\0' + d.read_bytes() + b'\0')
    out = []
    for src in kept(sorted((prog.MATCH / 'src').glob('*.c'))):
        if ONLY and src.name != ONLY:
            continue
        obj = objdir / (src.stem + '.obj')
        stamp = obj.with_suffix('.key')
        key = hashlib.sha1(dh.digest() + src.read_bytes()).hexdigest()
        msg = ''
        if not obj.exists() or not stamp.exists() or stamp.read_text() != key:
            stamp.unlink(missing_ok=True)
            r = subprocess.run([str(ROOT / 'tools/cw.sh'), str(src), str(obj)], capture_output=True, text=True)
            msg = r.stdout.strip()
            if obj.exists() and obj.stat().st_size:
                stamp.write_text(key)
        out.append((src, obj if obj.exists() and obj.stat().st_size else None, msg))
    return out


# --- the SH-4 instructions that matter for the block comparison ---------------------------------------------
def sext(v, bits):
    return v - (1 << bits) if v & (1 << (bits - 1)) else v


def branch(op, pc):
    """(kind, target, delayed) of a control transfer, or None"""
    hi = op & 0xFF00
    if hi in (0x8900, 0x8B00, 0x8D00, 0x8F00):
        return ('bt' if hi in (0x8900, 0x8D00) else 'bf'), pc + 4 + sext(op & 0xFF, 8) * 2, hi in (0x8D00, 0x8F00)
    if op & 0xF000 == 0xA000:
        return 'bra', pc + 4 + sext(op & 0xFFF, 12) * 2, True
    if op & 0xF000 == 0xB000:
        return 'bsr', pc + 4 + sext(op & 0xFFF, 12) * 2, True
    if op in (0x000B, 0x002B):
        return 'rts', None, True
    if op & 0xF0FF == 0x402B:
        return 'jmp', None, True
    if op & 0xF0FF == 0x0023:
        return 'braf', None, True
    if op & 0xF0FF in (0x400B, 0x0003):
        return 'call', None, True
    return None


def byte_load(op):
    """the register a mov.b load writes, or None"""
    if op & 0xF00B == 0x6000 and op & 3 == 0:       # mov.b @Rm,Rn / @Rm+,Rn
        return (op >> 8) & 15
    if op & 0xF00F == 0x000C or op & 0xFF00 in (0x8400, 0xC400):
        return (op >> 8) & 15 if op & 0xF000 == 0 else 0
    return None


def analyse(w16, lit32, start, end):
    analyse.folds = 0
    """the routine's basic blocks, each a list of normalised instructions; None if it has a computed jump"""
    seen, leaders, work = {}, {start}, [start]
    while work:
        pc = work.pop()
        while start <= pc < end and pc not in seen:
            op = w16(pc)
            seen[pc] = op
            b = branch(op, pc)
            if b is None:
                pc += 2
                continue
            kind, target, delayed = b
            if delayed:
                seen[pc + 2] = w16(pc + 2)
            nxt = pc + (4 if delayed else 2)
            if kind in ('jmp', 'braf'):
                return None
            if kind in ('bt', 'bf', 'bra') and start <= target < end:
                leaders.add(target)
                work.append(target)
            if kind in ('bt', 'bf', 'bra', 'rts'):
                leaders.add(nxt)
            if kind in ('bra', 'rts'):
                break
            pc = nxt
    order = sorted(seen)
    index = {a: i for i, a in enumerate(sorted(x for x in leaders if x in seen))}
    blocks, open_lit = [], {}
    analyse.folds = 0
    for pc in order:
        if pc in index:
            blocks.append([])
            open_lit = {}
        op = seen[pc]
        b = branch(op, pc)
        if op == 0x0009:
            continue
        n, m, top = (op >> 8) & 15, (op >> 4) & 15, op >> 12
        blk = blocks[-1]
        # a constant built in a register: mov #imm (or a pool word), then or #imm,r0 and shifts left, with
        # nothing else using the register between. The game's compiler builds many this way; ours loads them
        # from the pool. Both come out as one ('lit', register, value).
        reg, val = (0, None) if op & 0xFF00 == 0xCB00 else (n, None)
        if reg in open_lit and isinstance(blk[open_lit[reg]][2], int):
            v = blk[open_lit[reg]][2]
            if op & 0xFF00 == 0xCB00:
                val = v | (op & 0xFF)
            elif op & 0xF0FF in (0x4018, 0x4028, 0x4008, 0x4000, 0x4020):
                val = (v << {0x18: 8, 0x28: 16, 0x08: 2, 0x00: 1, 0x20: 1}[op & 0xFF]) & 0xFFFFFFFF
            if val is not None:
                blk[open_lit[reg]] = ('lit', reg, val)
                analyse.folds += 1
                continue
        # anything else that may use a register ends its constant
        used = {n, m}
        if top in (8, 0xC) or (top == 0 and op & 15 in (4, 5, 6, 0xC, 0xD, 0xE)) or (top == 0xF and op & 15 in (6, 7)):
            used.add(0)
        for x in used:
            open_lit.pop(x, None)
        if b and b[0] in ('bt', 'bf', 'bra', 'bsr'):
            t = ('br', b[0], index.get(b[1], 'out'))
        elif top == 0xD:
            t = ('lit', n, lit32((pc & ~3) + 4 + (op & 0xFF) * 4))
        elif top == 0x9:
            t = ('lit', n, sext(w16(pc + 4 + (op & 0xFF) * 2), 16) & 0xFFFFFFFF)
        elif top == 0xE:
            t = ('lit', n, sext(op & 0xFF, 8) & 0xFFFFFFFF)
        elif op & 0xFF00 == 0xC700:
            t = ('mova', lit32((pc & ~3) + 4 + (op & 0xFF) * 4))
        else:
            t = ('i', op)
        # a post-increment load is the plain load and an add: the game's compiler merges them, ours only in a
        # loop written with *p++
        if t[0] == 'i' and op & 0xF00F == 0xF009:
            blk += [('i', op & 0xFFF0 | 8), ('i', 0x7004 | m << 8)]
        elif t[0] == 'i' and op & 0xF00C == 0x6004 and op & 3 != 3 and n != m and m != 15:
            blk += [('i', op & 0xFFF0 | (op & 3)), ('i', 0x7000 | m << 8 | 1 << (op & 3))]
        elif t[0] == 'i' and op & 0xF00C == 0x600C and n == m and blk and blk[-1] == t:
            pass                                  # extu/exts Rn,Rn twice: ours repeats it, the game's never does
        elif t[0] == 'i' and op & 0xF00F == 0x600E and n == m and blk and blk[-1][0] == 'i' and byte_load(blk[-1][1]) == n:
            pass                                  # exts.b after a byte load, which sign-extends already: ours adds it
        else:
            blk.append(t)
            if t[0] == 'lit':
                open_lit[n] = len(blk) - 1
    return blocks


class Linker:
    """the addresses of one source file's symbols: the names files', and, for a data object of the file that has
    no name there (the string pool @stringBase0, an initialiser @52, a table not named yet), the address the
    game's code has where ours refers to it, taken only if the game's bytes there are the object's"""

    def __init__(self, names, objects):
        self.addr, self.objects, self.placed, self.searched = dict(names), objects, {}, set()

    def resolve(self, sym, hint=None):
        if sym in self.addr:
            return self.addr[sym]
        if '_' + sym in self.addr:      # CodeWarrior's run-time helpers (__l_modu): one underscore is taken off
            return self.addr['_' + sym]
        m = re.fullmatch(r'(?:FUN|DAT|LAB|PTR)_([0-9a-fA-F]{8})', sym)
        if m:                       # not named yet: Ghidra's name is its address (match/include/todo.h)
            return int(m.group(1), 16)
        if hint is not None and sym in self.objects and self.fits(sym, hint):
            self.placed[sym] = hint
            return hint
        if sym in self.objects and sym not in self.searched:
            # unnamed data with no relocations of its own (a string pool): where its bytes occur once in the game
            self.searched.add(sym)
            data, relocs = self.objects[sym]
            if data is not None and not relocs and len(data) >= 8:
                found, at = [], game.find(data)
                while at >= 0 and len(found) < 2:
                    found.append(at)
                    at = game.find(data, at + 1)
                if len(found) == 1 and self.fits(sym, BASE + found[0]):
                    self.placed[sym] = BASE + found[0]
                    return BASE + found[0]
        return None

    def fits(self, sym, at):
        """are the game's bytes at this address the object's (its own relocations resolved the same way)?"""
        data, relocs = self.objects[sym]
        if data is None or not BASE <= at <= BASE + len(game) - len(data):
            return False
        had = self.addr.get(sym)
        self.addr[sym] = at
        want = bytearray(data)
        for off, rtype, s2, addend in relocs:
            a = self.resolve(s2, struct.unpack_from('<I', game, at - BASE + off)[0] - addend) if rtype == 1 else None
            if a is None:
                break
            struct.pack_into('<I', want, off, (a + addend) & 0xFFFFFFFF)
        else:
            if bytes(want) == game[at - BASE:at - BASE + len(data)]:
                self.linked = getattr(self, 'linked', {})
                self.linked[sym] = (at, bytes(want))
                return True
        if had is None:
            del self.addr[sym]
        return False


def grade(name, addr, code, relocs, linker, funcs):
    """(status, note, linked bytes or None)"""
    size = len(code)
    linked, open_at, notes = bytearray(code), {}, []
    for off, rtype, sym, addend in relocs:
        if rtype != 1:
            return 'error', f'relocation type {rtype} not handled', None
        a = linker.resolve(sym, struct.unpack_from('<I', game, addr - BASE + off)[0] - addend)
        if a is None and sym in linker.objects:
            # a data object of the file with no name: try every address the game's routine has in its pools
            for o in range(addr - BASE & ~3, min(addr - BASE + size + 64, len(game) - 3), 4):
                a = linker.resolve(sym, struct.unpack_from('<I', game, o)[0] - addend)
                if a is not None:
                    break
        if a is not None:
            struct.pack_into('<I', linked, off, (a + addend) & 0xFFFFFFFF)
        else:
            open_at[off] = (sym, addend)
    theirs = game[addr - BASE:addr - BASE + size]
    masked = {o + k for o in open_at for k in range(4)}
    if all(linked[i] == theirs[i] or i in masked for i in range(size)):
        for off, (sym, addend) in sorted(open_at.items()):
            v = struct.unpack_from('<I', theirs, off)[0] - addend
            notes.append(f'{sym} is not named: the game has {v:08X} there')
        return 'match', '; '.join(notes), (None if open_at else bytes(linked))
    # not the same bytes: the same instructions per block?
    if open_at:
        notes.append('name first: ' + ', '.join(sorted({s for s, _ in open_at.values()})))

    def ours_lit(a):
        o = a - addr
        return ('sym', open_at[o][0]) if o in open_at else struct.unpack_from('<I', linked, o)[0]

    starts = sorted(funcs)
    nxt = next((s for s in starts if s > addr), addr + 0x1000)
    end_game = max(nxt, addr + 2)
    try:
        mine = analyse(lambda a: struct.unpack_from('<H', linked, a - addr)[0], ours_lit, addr, addr + size)
        his = analyse(lambda a: struct.unpack_from('<H', game, a - BASE)[0],
                      lambda a: struct.unpack_from('<I', game, a - BASE)[0], addr, end_game)
        his_folds = analyse.folds
    except struct.error:
        mine = his = None
    if mine is None or his is None:
        notes.append('computed jump: blocks not compared')
    elif len(mine) == len(his) and all(Counter(a) == Counter(b) for a, b in zip(mine, his)):
        why = []
        if his_folds:
            why.append('constants')
        if any(linked[i:i + 2] == linked[i + 2:i + 4] and linked[i] & 0x0C == 0x0C and linked[i + 1] & 0xF0 == 0x60
               for i in range(0, size - 3, 2)) or any(
               (lambda op, nx: nx & 0xF00F == 0x600E and (nx >> 8) & 15 == (nx >> 4) & 15 and byte_load(op) == (nx >> 8) & 15)(
                   struct.unpack_from('<H', linked, i)[0], struct.unpack_from('<H', linked, i + 2)[0])
               for i in range(0, size - 3, 2)):
            why.append('a doubled extu')
        if [[x for x in blk] for blk in mine] != his:
            why.append('order')
        return 'near', 'differs in ' + ' and '.join(why or ['layout']) + ('; ' + '; '.join(notes) if notes else ''), None
    code_end = addr - BASE + funcs.get(addr, size)
    if any(game[i + 1] >> 4 == 0xF and game[i] & 15 == 0xE for i in range(addr - BASE, code_end, 2)):
        notes.append('the game has fmac here, which its compiler makes and ours cannot')
    a = [bytes(linked[i:i + 2]) for i in range(0, size, 2)]
    b = [theirs[i:i + 2] for i in range(0, size, 2)]
    score = round(100 * difflib.SequenceMatcher(None, a, b, autojunk=False).ratio())
    return 'diff', f'{score}% alike' + ('; ' + '; '.join(notes) if notes else ''), None


def read_obj(obj):
    """an object's routines [(name, code, relocations)] and data objects {name: (bytes or None, relocations)}"""
    out, objects = [], {}
    with open(obj, 'rb') as f:
        e = ELFFile(f)
        secs = list(e.iter_sections())
        rel = {}
        for s in secs:
            if isinstance(s, RelocationSection):
                st = e.get_section(s['sh_link'])
                rel[s['sh_info']] = [(r['r_offset'], r['r_info_type'], st.get_symbol(r['r_info_sym']).name,
                                      r.entry.get('r_addend', 0)) for r in s.iter_relocations()]
        for s in e.get_section_by_name('.symtab').iter_symbols():
            kind = s['st_info']['type']
            if kind not in ('STT_FUNC', 'STT_OBJECT') or not s['st_size'] or not isinstance(s['st_shndx'], int):
                continue
            name, v, n = s.name[1:] if s.name.startswith('_') else s.name, s['st_value'], s['st_size']
            sec = secs[s['st_shndx']]
            code = sec.data()[v:v + n] if sec['sh_type'] != 'SHT_NOBITS' else None
            relocs = [(o - v, t, (sym[1:] if sym.startswith('_') else sym), a)
                      for o, t, sym, a in rel.get(s['st_shndx'], []) if v <= o < v + n]
            if kind == 'STT_FUNC':
                out.append((name, code, relocs))
            else:
                objects[name] = (code, relocs)
    return out, objects


def routines():
    """each source's compiled routines and data: (source name, compiler message, [(name, code, relocations)] or
    None, {data object: (bytes or None for bss, relocations)})"""
    for src, obj, msg in compile_all():
        if obj is None:
            yield src.name, msg, None, {}
            continue
        try:
            out, objects = read_obj(obj)
        except FileNotFoundError:       # being compiled again by someone else at this moment
            yield src.name, 'object not there (compiling?)', None, {}
            continue
        yield src.name, msg, out, objects


def main():
    global ONLY
    if '--file' in sys.argv:
        ONLY = Path(sys.argv[sys.argv.index('--file') + 1]).name
    names, funcs = load_names(), load_functions()
    rows, data_rows, image, laid, laid_data = [], [], bytearray(game), 0, 0
    tests = {}
    tfile = prog.MATCH / 'tests.tsv'
    if tfile.exists():
        for line in tfile.read_text().splitlines():
            if not line.startswith('#') and '\t' in line:
                k, v = line.split('\t')[:2]
                tests[k] = v
    for src, msg, rs, objects in routines():
        if msg:
            print(f'{src}: {msg}')
        if rs is None:
            rows.append((src, '(file)', 0, 0, 'error', 'does not compile'))
            continue
        linker = Linker(names, objects)
        named = {name: linker.fits(name, names[name]) for name, (data, _) in objects.items()
                 if data is not None and name in names}
        for name, code, relocs in rs:
            n = len(code)
            if name not in names:
                rows.append((src, name, 0, n, 'error', 'no address: add the name to names_game.tsv'))
                continue
            status, note, linked = grade(name, names[name], code, relocs, linker, funcs)
            if linked is not None:
                o = names[name] - BASE
                image[o:o + n] = bytes(n)
                image[o:o + n] = linked
                laid += 1
            if status != 'match' and name in tests:
                note = (note + '; ' if note else '') + 'run: ' + tests[name]
            rows.append((src, name, names[name], n, status, note))
        # the file's data: a named object must be the game's bytes at its address; one placed through the code
        # that refers to it was already checked there
        for name, (data, _) in objects.items():
            if data is None:
                continue
            if name in names:
                data_rows.append((src, name, names[name], len(data), 'match' if named[name] else 'diff', 'data'))
            elif name in linker.placed and not name.startswith('@'):
                data_rows.append((src, name, linker.placed[name], len(data), 'match',
                                  f'data; not named: add it at {linker.placed[name]:08X}'))
            elif name not in linker.placed and name not in linker.addr:
                data_rows.append((src, name, 0, len(data), 'diff', 'data; not placed: nothing matching refers to it'))
        for at, linked in getattr(linker, 'linked', {}).values():
            image[at - BASE:at - BASE + len(linked)] = linked
            laid_data += len(linked)

    if ONLY:
        for r in sorted(rows + data_rows, key=lambda r: r[2]):
            print(f'  {r[0]:12} {r[1]:28} {r[2]:08X} {r[3]:5}  {r[4]:6} {r[5]}')
        c = Counter(r[4] for r in rows)
        print(f'{ONLY}: match {c["match"]}, near {c["near"]}, diff {c["diff"]}, error {c["error"]}')
        sys.exit(0)

    # the report
    game_funcs = {a: s for a, s in funcs.items() if GAME0 <= a < GAME1}
    total_n, total_b = len(game_funcs), sum(game_funcs.values())
    by = {k: [r for r in rows if r[4] == k] for k in RANK}
    size_of = lambda r: game_funcs.get(r[2], r[3])
    lines = ['# Matching progress', '',
             'Made by `tools/check.sh` (`tools/matchcheck.py`); what the grades mean is in that file. Do not edit.', '',
             f'Treasure\'s code: {total_n:,} routines, {total_b:,} bytes (Ghidra\'s count, without constant pools).', '',
             '| Grade | Routines | Bytes | Of the game\'s code |', '|---|---:|---:|---:|']
    for k in ('match', 'near', 'diff', 'error'):
        b = sum(size_of(r) for r in by[k])
        lines.append(f'| {k} | {len(by[k])} | {b:,} | {100 * b / total_b:.2f}% |')
    ran = [r for r in rows if r[4] != 'match' and 'run: same' in r[5]]
    lines += ['', f'Of the {len(by["near"]) + len(by["diff"])} routines that are near or diff, {len(ran)} were run against '
              'the game\'s own in the interpreter and do the same (`tools/difftest.py`, `match/tests.py`).']
    lines += ['', '| File | Routine | Address | Bytes | Grade | Note |', '|---|---|---|---:|---|---|']
    for r in sorted(rows + data_rows, key=lambda r: (r[0], r[2])):
        lines.append(f'| {r[0]} | `{r[1]}` | {r[2]:08X} | {r[3]} | **{r[4]}** | {r[5]} |')
    (prog.MATCH / 'PROGRESS.md').write_text('\n'.join(lines) + '\n')

    # the build: every linked match over the program
    (ROOT / 'build').mkdir(exist_ok=True)
    prog.BUILT.write_bytes(image)
    same = hashlib.sha1(image).digest() == hashlib.sha1(game).digest()

    # the baseline
    base_file = prog.MATCH / 'status.tsv'
    old = {}
    if base_file.exists():
        for line in base_file.read_text().splitlines():
            if not line.startswith('#'):
                n, st = line.split('\t')[:2]
                old[n] = st
    now = {r[1]: r[4] for r in rows + data_rows}
    worse = [(n, st, now.get(n, 'gone')) for n, st in old.items() if RANK.get(now.get(n), -1) < RANK[st]]
    better = [(n, old.get(n, 'new'), st) for n, st in now.items() if RANK[st] > RANK.get(old.get(n), -1)]

    for r in sorted(rows + data_rows, key=lambda r: (r[0], r[2])):
        print(f'  {r[0]:12} {r[1]:28} {r[2]:08X} {r[3]:5}  {r[4]:6} {r[5]}')
    print(f'match {len(by["match"])}, near {len(by["near"])}, diff {len(by["diff"])}, error {len(by["error"])}'
          f' of {total_n:,} routines; {sum(size_of(r) for r in by["match"]):,} of {total_b:,} bytes matched')
    print(f'of the {len(by["near"]) + len(by["diff"])} near or diff, {len(ran)} run the same as the game\'s')
    print(f'data: {sum(1 for r in data_rows if r[4] == "match")} named objects match, '
          f'{sum(1 for r in data_rows if r[4] != "match")} do not; {laid_data:,} bytes of data laid in')
    print(f'build/main.bin: {laid} routines laid in, ' + ('identical to the game\'s program' if same else 'NOT the game\'s program'))
    for n, a, b in better:
        print(f'  better: {n}: {a} -> {b}')
    for n, a, b in worse:
        print(f'  WORSE:  {n}: {a} -> {b}')
    ok = same and (not worse or '--accept' in sys.argv)
    if not worse or '--accept' in sys.argv:
        base_file.write_text('# routine\tgrade\taddress  (the baseline: tools/matchcheck.py)\n' +
                             ''.join(f'{r[1]}\t{r[4]}\t{r[2]:08X}\n' for r in sorted(rows + data_rows, key=lambda r: r[2])))
    elif worse:
        print('baseline kept (match/status.tsv); fix the regressions or run with --accept')
    sys.exit(0 if ok else 1)


if __name__ == '__main__':
    main()
