"""Find SDK library objects (ELF, as CodeWarrior's .elf.lib archives and .obj.elf files hold them) in a
program image, byte for byte with each relocation's bytes taken as wildcards.

usage: libmatch.py PROGRAM.bin LOADADDR OUT.tsv LIB...

For each object, each section with bytes (.text, .rodata, .data ...) is looked for in the program; a section
found once, at a place no other object's section took, is a match. Its symbols then name addresses.
Written: OUT.tsv (address, size, kind: text/data for a section, func/obj for a symbol, name, object, library) and a summary on stdout.
"""
import io
import struct
import sys
from collections import defaultdict
from pathlib import Path

from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection


def ar_members(path):
    data = Path(path).read_bytes()
    if not data.startswith(b"!<arch>\n"):
        yield Path(path).name, data
        return
    o, names = 8, b""
    while o + 60 <= len(data):
        hdr = data[o:o + 60]
        name, size = hdr[:16].decode("latin-1").strip(), int(hdr[48:58].decode().strip())
        body = data[o + 60:o + 60 + size]
        if name == "//":
            names = body
        elif name.startswith("/") and name[1:].isdigit() and names:
            s = int(name[1:])
            name = names[s:names.index(b"\n", s)].decode("latin-1").rstrip("/")
            yield name, body
        elif name not in ("/", "__.SYMDEF"):
            yield name.rstrip("/"), body
        o += 60 + size + (size & 1)


# bytes a relocation writes, by SH ELF relocation type
RELSIZE = {1: 4, 2: 4, 3: 2, 4: 2, 5: 2, 6: 2, 7: 2, 8: 2, 9: 2, 10: 2, 11: 2, 12: 2, 13: 2, 14: 2, 15: 2,
           16: 2, 17: 2, 18: 2, 19: 2, 20: 2, 21: 2, 22: 2, 23: 2, 24: 2, 25: 2, 26: 2, 27: 2, 28: 2, 29: 2,
           30: 2, 31: 2, 32: 2, 33: 2, 34: 2, 35: 2, 36: 2, 37: 2, 38: 2, 39: 2, 40: 2, 41: 2, 42: 2, 43: 2,
           44: 2, 45: 2, 46: 2, 47: 2, 48: 2, 49: 2, 50: 2, 51: 2, 52: 2, 53: 2, 54: 2}


def objects(libs):
    for lib in libs:
        for name, body in ar_members(lib):
            if body[:4] != b"\x7fELF":
                continue
            try:
                elf = ELFFile(io.BytesIO(body))
            except Exception:
                continue
            yield lib, name, elf


def sections(elf):
    """{index: (name, bytes, mask)} for each allocated section with contents"""
    out = {}
    for i, s in enumerate(elf.iter_sections()):
        if s["sh_type"] == "SHT_PROGBITS" and s["sh_flags"] & 2 and s["sh_size"]:
            data = s.data()
            out[i] = [s.name, data, bytearray(b"\xff" * len(data)), s["sh_flags"] & 4]
    for rs in elf.iter_sections():
        if not isinstance(rs, RelocationSection):
            continue
        tgt = rs["sh_info"]
        if tgt not in out:
            continue
        mask = out[tgt][2]
        for r in rs.iter_relocations():
            t, off = r["r_info_type"], r["r_offset"]
            n = RELSIZE.get(t, 4)
            if t in (0,):  # R_SH_NONE
                continue
            if t == 1 or t == 2:  # DIR32, REL32
                n = 4
            elif t == 3:  # DIR8WPN
                n = 1 if False else 2
            for k in range(off, min(off + n, len(mask))):
                mask[k] = 0
    return out


def find_all(prog, data, mask, step=2):
    # anchor: the longest run of fixed bytes
    best, cur, start = (0, 0), 0, 0
    for i, m in enumerate(mask):
        if m:
            if cur == 0:
                start = i
            cur += 1
            if cur > best[1]:
                best = (start, cur)
        else:
            cur = 0
    a0, alen = best
    if alen < 8:
        return []
    alen = min(alen, 32)
    anchor = data[a0:a0 + alen]
    hits, i = [], prog.find(anchor)
    while i >= 0:
        base = i - a0
        if base >= 0 and base % step == 0 and base + len(data) <= len(prog):
            seg = prog[base:base + len(data)]
            if all((b ^ d) & m == 0 for b, d, m in zip(seg, data, mask)):
                hits.append(base)
        i = prog.find(anchor, i + 1)
    return hits


def main():
    prog_path, load, out_path, libs = sys.argv[1], int(sys.argv[2], 16), sys.argv[3], sys.argv[4:]
    prog = Path(prog_path).read_bytes()
    rows, taken, fn_rows = [], {}, []
    found = defaultdict(int)
    tried = defaultdict(int)
    for lib, name, elf in objects(libs):
        libn = Path(lib).name
        secs = sections(elf)
        symtab = elf.get_section_by_name(".symtab")
        tried[libn] += 1
        placed = {}
        for idx, (sname, data, mask, is_code) in secs.items():
            if len(data) < 12:
                continue
            hits = find_all(prog, data, mask, 2 if is_code else 1)
            if len(hits) == 1 and hits[0] not in taken:
                placed[idx] = hits[0]
        # second chance, routine by routine, for a code section not found whole (an object of another version
        # whose routines mostly did not change): each function symbol's bytes, by its size or up to the next one
        if symtab:
            syms = defaultdict(list)
            for sym in symtab.iter_symbols():
                idx = sym["st_shndx"]
                if isinstance(idx, int) and idx in secs and idx not in placed and secs[idx][3] and sym.name \
                        and not sym.name.startswith((".", "$")) and sym["st_info"]["type"] in ("STT_FUNC", "STT_NOTYPE"):
                    syms[idx].append((sym["st_value"], sym["st_size"], sym.name))
            for idx, lst in syms.items():
                lst = sorted(set(lst))
                data, mask = secs[idx][1], secs[idx][2]
                for k, (off, size, sname) in enumerate(lst):
                    end = off + size if size else (lst[k + 1][0] if k + 1 < len(lst) else len(data))
                    if end - off < 16:
                        continue
                    hits = [h for h in find_all(prog, data[off:end], mask[off:end], 2) if h not in taken]
                    if len(hits) == 1:
                        taken[hits[0]] = name
                        fn_rows.append((load + hits[0], end - off, "func", sname, name + " (routine alone)", libn))
        if not placed:
            continue
        found[libn] += 1
        for idx, at in placed.items():
            sname, data = secs[idx][0], secs[idx][1]
            taken[at] = name
            rows.append((load + at, len(data), "text" if secs[idx][3] else "data", sname, name, libn))
        if symtab:
            for sym in symtab.iter_symbols():
                idx = sym["st_shndx"]
                if isinstance(idx, int) and idx in placed and sym.name and sym["st_info"]["type"] in ("STT_FUNC", "STT_OBJECT", "STT_NOTYPE"):
                    if sym.name.startswith(".") or sym.name.startswith("$"):
                        continue
                    kind = "func" if secs[idx][3] else "obj"
                    rows.append((load + placed[idx] + sym["st_value"], sym["st_size"], kind, sym.name, name, libn))
    # a routine matched alone stays only where no whole section was placed over it
    spans = sorted((r[0], r[0] + r[1]) for r in rows if r[2] == "text")
    import bisect
    for r in fn_rows:
        i = bisect.bisect(spans, (r[0], 1 << 40)) - 1
        if i < 0 or not (spans[i][0] <= r[0] < spans[i][1]):
            rows.append(r)
            found[r[5] + " (routines alone)"] += 1
    rows.sort()
    with open(out_path, "w") as f:
        f.write("# address\tsize\tkind\tname\tobject\tlibrary\n")
        for r in rows:
            f.write("%08X\t%d\t%s\t%s\t%s\t%s\n" % r)
    code = sum(r[1] for r in rows if r[2] in ("text", "data"))
    print(f"{len(rows)} rows, {code:,} bytes of sections placed")
    for libn in sorted(tried):
        print(f"  {libn:28} {found[libn]:4} of {tried[libn]:4} objects found"
              + (f", and {found[libn + ' (routines alone)']} routines matched alone" if found[libn + ' (routines alone)'] else ""))


if __name__ == "__main__":
    main()
