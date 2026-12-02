"""Place the game's C-defined data at its arcade addresses.

Called by gen_host.py. The C is compiled with -fdata-sections -fno-common, so each global or static variable is the
only thing in its own input section (.data.NAME, .bss.NAME, .rodata.NAME). For every such variable whose name a names
file gives as `data` with an address, the linker script it writes puts that input section at the arcade address in an
output section of its own that is not loaded (INFO): every reference to the variable, from its own object (relocations
against the section) or from another or the host (against the symbol), resolves to the arcade address, and nothing of
the C's initial value is in the executable. The value comes from the image main.c loads there.

It reads the objects itself (ELF32, little endian: i686 and ARM EABI, REL or RELA) and reports:
  - the variables placed (globals, statics) and those that stay in the host (no address; or no section of their own);
  - every initialiser that differs from the image's bytes at that address (relocated words are resolved where the
    target has an address and compared too; words pointing at things the host holds, e.g. string literals, are skipped);
  - uninitialised variables below the game's bss (main.c's clear), which the host zeroes itself;
  - variables bigger than the gap to the next named data address.
"""
import re
import struct
import sys
from pathlib import Path

BSS_FROM = 0x8C120000
IMAGE_AT = 0x8C020000
RAM_END = 0x8E000000
SECNAME = re.compile(r"\.(?:data|bss|rodata)(?:\.rel(?:\.ro)?(?:\.local)?)?\.(.+)")
R_ABS32 = {3: (1,), 40: (2,)}      # e_machine -> relocation types that store S + A in a word (i386, ARM)


class Elf:
    def __init__(self, path):
        d = self.d = Path(path).read_bytes()
        assert d[:4] == b"\x7fELF" and d[4] == 1 and d[5] == 1, path
        self.machine = struct.unpack_from("<H", d, 18)[0]
        shoff, = struct.unpack_from("<I", d, 32)
        shentsize, shnum, shstrndx = struct.unpack_from("<HHH", d, 46)
        self.sec = []
        for i in range(shnum):
            nm, ty, fl, ad, off, sz, lk, inf, al, es = struct.unpack_from("<IIIIIIIIII", d, shoff + i * shentsize)
            self.sec.append(dict(nameoff=nm, type=ty, flags=fl, off=off, size=sz, link=lk, info=inf, align=al, ent=es))
        stro = self.sec[shstrndx]["off"]
        for s in self.sec:
            s["name"] = self.cstr(stro + s["nameoff"])
        self.syms = []
        for s in self.sec:
            if s["type"] == 2:
                so = self.sec[s["link"]]["off"]
                for k in range(s["size"] // 16):
                    nm, v, sz, info, oth, sh = struct.unpack_from("<IIIBBH", d, s["off"] + k * 16)
                    self.syms.append(dict(name=self.cstr(so + nm), value=v, size=sz, bind=info >> 4, type=info & 15,
                                          shndx=sh))
        self.rels = {}      # section index -> [(offset, symindex, type, addend or None)]
        for s in self.sec:
            if s["type"] in (4, 9):
                es = 12 if s["type"] == 4 else 8
                lst = self.rels.setdefault(s["info"], [])
                for k in range(s["size"] // es):
                    o = struct.unpack_from("<II", d, s["off"] + k * es)
                    ad = struct.unpack_from("<i", d, s["off"] + k * es + 8)[0] if es == 12 else None
                    lst.append((o[0], o[1] >> 8, o[1] & 255, ad))

    def cstr(self, o):
        e = self.d.index(b"\0", o)
        return self.d[o:e].decode()

    def bytes(self, i):
        s = self.sec[i]
        return b"" if s["type"] == 8 else self.d[s["off"]:s["off"] + s["size"]]


def place(root, out, objs, by_name, alias_funcs, log):
    """objs: the game's object paths (as they are linked: out/obj/NAME.o). Returns the linker script's text and the
    zero table [(address, size)]."""
    image = (root / "work/main.bin").read_bytes()
    data_names = {n: a for n, (a, k) in by_name.items() if k == "data"}
    # every data address (for the gap check)
    addrs = sorted({a for a in data_names.values()})
    elfs = {o: Elf(o) for o in objs}

    # which variables: name -> [(obj, symindex)]
    cand, hostside = {}, []
    for o, e in elfs.items():
        for i, s in enumerate(e.syms):
            if s["type"] != 1 or s["shndx"] in (0, 0xFFF1, 0xFFF2) or s["shndx"] >= 0xFF00:
                if s["type"] == 1 and s["shndx"] == 0xFFF2 and s["name"] in data_names:
                    hostside.append((s["name"], "common symbol: needs -fno-common"))
                continue
            sec = e.sec[s["shndx"]]
            if not sec["flags"] & 2 or sec["flags"] & 4:    # not allocated, or code
                continue
            cand.setdefault(s["name"], []).append((o, i))
    placed = {}         # (obj, section index) -> (address, name)
    placed_sym = {}     # name -> address
    stat = dict(globals=0, statics=0)
    bssz, mism, over, skipw, cmpw = [], [], [], 0, 0
    notes = []
    todo = []
    for n, lst in sorted(cand.items()):
        if n not in data_names:
            continue
        a = data_names[n]
        isstatic = [e for e in (elfs[o].syms[i]["bind"] == 0 for o, i in lst)]
        if any(isstatic) and len(lst) > 1:
            notes.append("%s: %d definitions (static, same name in several objects), left in the host" % (n, len(lst)))
            hostside.append((n, "name used by %d objects" % len(lst)))
            continue
        for o, i in lst:
            e = elfs[o]
            s = e.syms[i]
            sec = e.sec[s["shndx"]]
            m = SECNAME.fullmatch(sec["name"])
            if s["value"] != 0 or s["size"] != sec["size"] or not m or not m.group(1).startswith(n):
                hostside.append((n, "not alone in its section (%s)" % sec["name"]))
                continue
            key = (o, s["shndx"])
            if key in placed and placed[key][0] != a:
                notes.append("%s: section %s already placed at %08X by %s (this one %08X)" %
                             (n, sec["name"], placed[key][0], placed[key][1], a))
                continue
            placed[key] = (a, n)
            placed_sym[n] = a
            stat["statics" if s["bind"] == 0 else "globals"] += 1
            todo.append((n, o, i, a))
    for n, lst in sorted(cand.items()):
        if n not in data_names:
            hostside.append((n, "no address in the names files (%s)" % ",".join(
                ("static " if elfs[o].syms[i]["bind"] == 0 else "") + Path(o).name for o, i in lst)))
    # checks
    for n, o, i, a in todo:
        e = elfs[o]
        s = e.syms[i]
        sec = e.sec[s["shndx"]]
        size = s["size"]
        nxt = next((x for x in addrs if x > a), RAM_END)
        if a + size > nxt:
            over.append("%s %08X size %d runs into the next named data address %08X (%d bytes over)" %
                        (n, a, size, nxt, a + size - nxt))
        if not (0x8C000000 <= a and a + size <= RAM_END):
            over.append("%s %08X outside the RAM" % (n, a))
        if sec["type"] == 8:        # NOBITS
            if a < BSS_FROM:
                off = a - IMAGE_AT
                nz = any(image[off:off + size])
                bssz.append((a, size, n, nz))
            continue
        img = image[a - IMAGE_AT:a - IMAGE_AT + size]
        if len(img) < size or a < IMAGE_AT:
            notes.append("%s: initialised data at %08X is outside the image" % (n, a))
            continue
        mine = bytearray(e.bytes(s["shndx"]))
        known = bytearray(len(mine))        # 1 = a word to compare
        known[:] = b"\x01" * len(mine)
        for (ro, si, rt, ad) in e.rels.get(s["shndx"], []):
            if rt not in R_ABS32.get(e.machine, ()):
                for k in range(ro, min(ro + 4, len(mine))):
                    known[k] = 0
                skipw += 1
                continue
            add = ad if ad is not None else struct.unpack_from("<i", mine, ro)[0]
            t = e.syms[si]
            tv = None
            if t["type"] == 3:          # a section symbol: placed?
                p = placed.get((o, t["shndx"]))
                if p:
                    tv = p[0] + add
            else:
                nm = t["name"]
                if nm in placed_sym:
                    tv = placed_sym[nm] + add
                elif nm in by_name:
                    tv = by_name[nm][0] + add
                elif nm[:4] in ("FUN_", "DAT_", "PTR_", "LAB_") and len(nm) == 12:
                    tv = int(nm[4:], 16) + add
                elif nm in alias_funcs:
                    tv = alias_funcs[nm] + add
            if tv is None:
                for k in range(ro, min(ro + 4, len(mine))):
                    known[k] = 0
                skipw += 1
            else:
                struct.pack_into("<I", mine, ro, tv & 0xFFFFFFFF)
                cmpw += 1
        diffs = [k for k in range(size) if known[k] and mine[k] != img[k]]
        if diffs:
            mism.append("%s at %08X (%s): %d of %d bytes differ, first at +0x%X (C %02X, image %02X)" %
                        (n, a, Path(o).name, len(diffs), size, diffs[0], mine[diffs[0]], img[diffs[0]]))
    # linker script
    ls = ["/* generated by place_data.py: the game's C data at its arcade addresses (not loaded: main.c reads the image) */",
          "SECTIONS", "{"]
    # two variables at one arcade address (the game's nj_param and nj_tex_state: one cell, two C names) get output
    # sections of their own names: a second section with the same name is merged into the first by some linkers
    # (binutils 2.35 put nj_tex_state 4 bytes further on, at 8C11ECCC, over nj_buf), and then they are not aliases
    seen = {}
    for (o, si), (a, n) in sorted(placed.items(), key=lambda kv: kv[1][0]):
        sn = elfs[o].sec[si]["name"]
        k = seen.get(a, 0)
        seen[a] = k + 1
        ls.append("  .ika_%08X%s 0x%08X (INFO) : SUBALIGN(1) { *%s(%s) }" % (a, "_%d" % k if k else "", a,
                                                                       "/obj/" + Path(o).name, sn))
    ls += ["}", "INSERT AFTER .bss;", ""]
    # report
    ng, ns = stat["globals"], stat["statics"]
    log.append("place_data: %d C data variables placed at their arcade address (%d globals, %d statics; %d sections), "
               "%d stay in the host (listed in place.log)" % (len(todo), ng, ns, len(placed), len(hostside)))
    log.append("place_data: initialisers compared against the image: %d relocated words resolved, %d words skipped "
               "(pointers into the host's literals or unnamed things); %d mismatches" % (cmpw, skipw, len(mism)))
    for l in mism:
        log.append("  MISMATCH " + l)
    for l in over:
        log.append("  OVERLAP " + l)
    for a, sz, n, nz in sorted(bssz):
        log.append("  zeroed by the host (below the game's bss): %s %08X +%d%s" %
                   (n, a, sz, " (the image holds NON-ZERO bytes there)" if nz else ""))
    for n, why in hostside:
        log.append("  host: %s: %s" % (n, why))
    noaddr = [n for n, why in hostside if why.startswith("no address")]
    for l in notes:
        log.append("  note: " + l)
    missing = sorted(n for n in data_names if n not in placed_sym)
    log.append("place_data: %d data names with an address that no C object defines (the image's own: %s)" %
               (len(missing), " ".join(missing[:12]) + (" ..." if len(missing) > 12 else "")))
    (out / "place.log").write_text("\n".join(log) + "\n")
    return "\n".join(ls), [(a, sz) for a, sz, n, nz in bssz], log
