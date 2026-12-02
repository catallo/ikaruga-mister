"""Write what the native Ikaruga build needs beyond the game's C: the names its objects use and nothing defines.

usage: gen_host.py ROOT OUTDIR NM OBJCOPY OBJECTS...

ROOT is the ikaruga folder (names, pointers.tsv, work/main.bin), OUTDIR the build's generated folder, OBJECTS the
game's objects (the C) followed by "--host" and the host's own objects (port/host/*.o, which define real bodies).
Writes:
  OUTDIR/obj/*.o        the game's objects: `main` renamed ika_game_main, the statics that a name file gives an
                        address made global (a routine whose address the image stores, or a FUN_ names)
  OUTDIR/place.ld       the C's data (tools/place_data.py) at its arcade addresses; place.log lists what it did
  OUTDIR/host_defs.ld   (an implicit linker script) the program's data at its own address: DAT_xxxxxxxx, PTR_xxxxxxxx,
                        and the data names of names_*.tsv and match/names; the FUN_ aliases of game routines
  OUTDIR/host_gen.c     a stub for each library routine nothing defines (it logs its name the first time it is
                        called, returns 0 in r0, r1 and s0), the table of the image's code pointers
                        (pointers.tsv rows in the data whose value is code) and the data's relocation to the C
  OUTDIR/stubs.tsv      the stubs: name, address, what names say it is
Nothing of the game's data is written.
"""
import os
import re
import subprocess
import sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from pathlib import Path

CODE = (0x8C0210E8, 0x8C0D5890)      # the libraries' and the game's code
GAME = (0x8C078374, 0x8C0D5890)      # the game's code: the C replaces it
if os.environ.get("IKA_PROG") == "test":     # the test program (the Makefile's IKA_PROG=test): its code, its own part
    CODE = (0x8C0210E8, 0x8C052760)
    GAME = (0x8C04D528, 0x8C04FA98)
RAM = (0x8C000000, 0x8E000000)


def mask(a):
    return (a & 0x1FFFFFFF) | 0x8C000000 if (a & 0x1FFFFFFF) < 0x02000000 else a


def main():
    root, out, nm, objcopy = Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3], sys.argv[4]
    args = sys.argv[5:]
    i = args.index("--host") if "--host" in args else len(args)
    game_objs, host_objs = args[:i], args[i + 1:]
    (out / "obj").mkdir(parents=True, exist_ok=True)
    # the link takes OUTDIR/obj/*.o: an object left there by an earlier build with other sources (IKA_WIP=1's files
    # that are not committed) would be linked into this one, so only this build's objects stay
    keep = {Path(o).name for o in game_objs}
    for stale in (out / "obj").glob("*.o"):
        if stale.name not in keep:
            stale.unlink()

    # names: name -> (address, kind); address -> [names]
    by_name, by_addr = {}, {}
    files = [root / "names_sdk.tsv", root / "names_cwrt.tsv", root / "names_game.tsv",
             *sorted((root / "match/names").glob("*.tsv"))]
    for f in files:
        for line in f.read_text().splitlines():
            p = line.split("\t")
            if line.startswith("#") or len(p) < 3:
                continue
            try:
                a = int(p[0], 16)
            except ValueError:
                continue
            by_name.setdefault(p[1], (a, p[2]))
            by_addr.setdefault(a, [])
            if p[1] not in by_addr[a]:
                by_addr[a].append(p[1])

    def syms(objs, flt):
        r = subprocess.run([nm, *flt, *objs], capture_output=True, text=True, check=True).stdout
        res = []
        cur = None
        for l in r.splitlines():
            if l.endswith(":"):
                cur = l[:-1]
                continue
            p = l.split()
            if len(p) == 3:
                res.append((cur, p[1], p[2]))
            elif len(p) == 2:
                res.append((cur, p[0], p[1]))
        return res

    allobjs = game_objs + host_objs
    ginfo = syms(game_objs, ["-A"]) if False else None
    # nm with one object per call keeps the file names simple
    defined, local_funcs, undefined = {}, {}, set()
    for o in allobjs:
        for _, t, n in syms([o], []):
            if t == "U":
                undefined.add(n)
            elif t in "TDBRVWSC" and t.isupper():
                defined[n] = o
            elif t == "t":
                local_funcs.setdefault(n, []).append(o)
    host_def = set()
    for o in host_objs:
        for _, t, n in syms([o], []):
            if t.isupper() and t != "U":
                host_def.add(n)

    # a routine named in the names files, static in the C: made global
    glob = {}
    for n, os_ in local_funcs.items():
        if n in by_name and n not in defined and by_name[n][1] == "func" and len(os_) == 1:
            glob.setdefault(os_[0], []).append(n)
            defined[n] = os_[0]
    dup = [n for n, os_ in local_funcs.items() if n in by_name and len(os_) > 1]
    for o in game_objs:
        cmd = [objcopy, "--redefine-sym", "main=ika_game_main"]
        for n in glob.get(o, []):
            cmd += ["--globalize-symbol", n]
        subprocess.run(cmd + [o, str(out / "obj" / Path(o).name)], check=True)

    # the game's C data at its arcade addresses (tools/place_data.py)
    import place_data
    log = []
    script, zero, log = place_data.place(root, out, [str(out / "obj" / Path(o).name) for o in game_objs], by_name, {},
                                         log)
    (out / "place.ld").write_text(script)
    sys.stderr.write("\n".join(l for l in log if not l.startswith("  host:") and "zeroed" not in l) + "\n")
    hl = [l[8:].split(":")[0] for l in log if l.startswith("  host:")]
    sys.stderr.write("place_data: staying in the host: " + " ".join(hl) + "\n")

    # the C library's (glibc's own, for the target) bind to it, whatever a names file calls the SDK's copy
    libc_syms = set()
    # IKA_LIBDL: a second library the C library's names come from (glibc 2.31's dlopen and friends, the MiSTer)
    for lib in [os.environ.get("IKA_LIBC", "/usr/arm-linux-gnueabihf/lib/libc.so.6"), os.environ.get("IKA_LIBDL")]:
        if not lib:
            continue
        r = subprocess.run([nm, "-D", "--defined-only", lib], capture_output=True, text=True)
        for l in r.stdout.splitlines():
            p = l.split()
            if len(p) >= 3:
                libc_syms.add(p[2].split("@")[0])
    need = sorted(n for n in undefined if n not in defined)
    ld, stubs, notes = [], {}, []     # stubs: canonical name -> (address, what)
    alias = {}

    def c_name_at(addr):
        for n in by_addr.get(addr, []):
            if n in defined and by_name[n][1] == "func":
                return n
        return None

    def canon_stub(addr, hint=None):
        """the stub that stands for the library routine at addr"""
        if addr in canon_cache:
            return canon_cache[addr]
        if "FUN_%08x" % addr in defined:      # the host gives it a real body
            return "FUN_%08x" % addr
        names = [n for n in by_addr.get(addr, []) if by_name[n][1] == "func"]
        n = hint or (names[0] if names else "FUN_%08x" % addr)
        canon_cache[addr] = n
        stubs[n] = (addr, ",".join(names))
        return n
    canon_cache = {}
    libc = []
    for n in need:
        m = re.fullmatch(r"(DAT|PTR|FUN|LAB)_([0-9a-f]{8})", n)
        if m:
            kind, a = m.group(1), int(m.group(2), 16)
            if kind in ("DAT", "PTR"):
                if not RAM[0] <= mask(a) < RAM[1]:
                    notes.append("%s: address outside the RAM" % n)
                ld.append("%s = 0x%08X;" % (n, a))
                continue
            c = c_name_at(a)
            if c:
                alias[n] = c
            else:
                alias[n] = canon_stub(a, n if n not in by_name else None)
            continue
        if n in libc_syms:
            libc.append(n)
            continue
        if n in by_name:
            a, k = by_name[n]
            if k == "data":
                ld.append("%s = 0x%08X;" % (n, a))
            else:
                if n in host_def:
                    continue
                # the test program (IKA_PROG=test): a routine the port defines under another name of the same address
                # (the game's address name, names_test.tsv) is that routine, not a stub
                if os.environ.get("IKA_PROG") == "test" and c_name_at(a):
                    alias[n] = c_name_at(a)
                    continue
                c = canon_stub(a, n)
                if c != n:
                    alias[n] = c
            continue
        libc.append(n)
    for n, c in alias.items():
        if n != c:
            ld.append("%s = %s;" % (n, c))

    # the image's code pointers: data words whose value is code
    reloc, mid = [], []
    for line in (root / "pointers.tsv").read_text().splitlines():
        if line.startswith("#"):
            continue
        p = line.split("\t")
        if len(p) < 4 or p[2] != "data":
            continue
        a, v = int(p[0], 16), int(p[1], 16)
        if not CODE[0] <= v < CODE[1] or v & 1:
            continue
        c = c_name_at(v)
        if not c:
            c = next((n for n in by_addr.get(v, []) if n in libc_syms), None)
        if not c:
            if v in by_addr or v in canon_cache:
                c = canon_stub(v)
            elif GAME[0] <= v:
                mid.append((a, v))
                c = canon_stub(v, "LAB_%08x" % v)
            else:
                c = canon_stub(v)
        reloc.append((a, c))

    # a stub or a symbol for a name that a stub of this address already stands for needs nothing more
    ordered = sorted(stubs.items(), key=lambda kv: kv[1][0])
    g = ["/* generated by gen_host.py: stubs, code pointers */", "struct ika_stub { const char *name; int hits; };"]
    g.append("struct ika_stub ika_stubs[] = {")
    for n, (a, w) in ordered:
        g.append('    {"%s%s", 0},' % (n, " 0x%08X" % a if a else ""))
    g.append("};")
    g.append("const int ika_stub_count = %d;" % len(ordered))
    x86 = os.environ.get("IKA_ARCH") == "i686"
    g.append('__asm__(".text");' if x86 else '__asm__(".arm\\n.text");')
    g.append("extern void ika_stub_hit(struct ika_stub *s);")
    for k, (n, (a, w)) in enumerate(ordered):
        if x86:     # 12 bytes below the return address keep the stack 16-aligned at the call; a stub returns 0
            g.append('__asm__(".globl %s\\n.type %s,@function\\n%s:\\n subl $8,%%esp\\n pushl $ika_stubs+%d\\n'
                     ' call ika_stub_hit\\n addl $12,%%esp\\n xorl %%eax,%%eax\\n xorl %%edx,%%edx\\n ret\\n");'
                     % (n, n, n, 8 * k))
        else:
            g.append('__asm__(".globl %s\\n.type %s,%%function\\n%s:\\n push {r0-r3,r4,lr}\\n ldr r0,=ika_stubs+%d\\n'
                     ' bl ika_stub_hit\\n pop {r0-r3,r4,lr}\\n mov r0,#0\\n mov r1,#0\\n vmov s0,r0\\n vmov s1,r0\\n'
                     ' bx lr\\n.ltorg\\n");' % (n, n, n, 8 * k))
    names = sorted({c for _, c in reloc})
    for n in names:
        g.append("extern char %s[];" % n)
    g.append("const struct { unsigned addr; void *fn; } ika_reloc[] = {")
    for a, c in reloc:
        g.append("    {0x%08X, %s}," % (a, c))
    g.append("};")
    g.append("const int ika_reloc_count = %d;" % len(reloc))
    g.append("/* the C's uninitialised data that lies below the game's bss: main.c zeroes it after loading the image */")
    g.append("const struct { unsigned addr, size; } ika_zero[] = {")
    for a, sz in sorted(zero):
        g.append("    {0x%08X, %d}," % (a, sz))
    g.append("    {0, 0}")
    g.append("};")
    (out / "host_gen.c").write_text("\n".join(g) + "\n")
    (out / "host_defs.ld").write_text("\n".join(ld) + "\n")
    (out / "stubs.tsv").write_text("".join("%s\t%08X\t%s\n" % (n, a, w) for n, (a, w) in ordered))
    sys.stderr.write("gen_host: %d stubs, %d data/alias symbols, %d code pointers (%d into the middle of game code), "
                     "%d left to libc/libgcc: %s\n" % (len(ordered), len(ld), len(reloc), len(mid), len(libc),
                                                       " ".join(libc)))
    for n in notes + ["duplicate static " + d for d in dup] + ["mid %08X -> %08X" % m for m in mid[:20]]:
        sys.stderr.write("  " + n + "\n")


main()
