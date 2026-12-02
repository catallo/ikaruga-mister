#!/bin/bash
# rebuild.sh: everything in work/ and the Ghidra project, from the disc in rom/. Run from anywhere.
#   tools/rebuild.sh          the whole chain (about 10 minutes)
#   tools/rebuild.sh names    only apply names_sdk.tsv/names_game.tsv and export again (about 2 minutes)
set -e
cd "$(dirname "$0")/.."
PY=".venv/bin/python -I"
G=../ghidra/ghidra_12.2_PUBLIC/support/analyzeHeadless
K=../sdk/x_kunoichi202/kunoichi202/lib/Mwerks
export MAXMEM=6G
TEXT_END=8C0D5890          # where the program's code ends and its data begins
NAMES="$PWD/names_sdk.tsv $PWD/names_cwrt.tsv $PWD/names_game.tsv"
# Ghidra's SH4 compiler spec, fixed for the FPU (fr12-15 and FPSCR's SZ/PR/FR kept over calls; no dr arguments)
$PY tools/ghidra/patch_cspec.py ../ghidra/ghidra_12.2_PUBLIC
gh() { nice -n 19 $G "$PWD/ghidra_proj" ikaruga "$@" -scriptPath "$PWD/tools/ghidra"; }
export_all() {
    rm -f work/ghidra_out/decomp_*.c
    gh -process main.bin -noanalysis -postScript IkExport.java "$PWD/work/ghidra_out" 1 > work/ghidra_export.log 2>&1
    grep -h -o "IkExport: .*" work/ghidra_export.log
}

# the stage scripts (stage1-5 and mode 11's), listed, and the game's routines they call
scripts() {
    for t in 8C0E0E34:st1 8C0E7BB8:st2 8C0EE46C:st3 8C0F3F68:st4 8C0F762C:st5 8C115BA4:mode11; do
        $PY tools/scriptdis.py work/main.bin work/ghidra_out/functions.tsv ${t%%:*} > work/script_${t##*:}.txt
    done
    grep -h -o -E "call1?[48]? ([0-9A-F]{8}|FUN_[0-9a-f]{8})" work/script_*.txt | grep -o -E "[0-9A-Fa-f]{8}$" |
        tr a-f A-F | sort -u | awk '{a=strtonum("0x"$1); if (a>=0x8c077fc0 && a<0x8c0d5890) print}' > work/script_routines.txt
    echo "$(wc -l < work/script_routines.txt) routines called by the stage scripts"
}

if [ "$1" = names ]; then
    scripts
    gh -process main.bin -preScript IkAddFuncs.java "$PWD/work/task_routines.txt" > /dev/null 2>&1
    gh -process main.bin -preScript IkAddFuncs.java "$PWD/work/script_routines.txt" > work/ghidra_scripts.log 2>&1
    grep -h -o "IkAddFuncs: .*" work/ghidra_scripts.log
    gh -process main.bin -preScript IkNames.java $NAMES > work/ghidra_names.log 2>&1
    grep -h -o "IkNames: .*" work/ghidra_names.log
    export_all
    scripts
    exit
fi

mkdir -p work ghidra_proj
$PY tools/ikrom.py rom work/disc
$PY tools/romfs.py work/disc/IKARUGA.BIN.dec work/romfs > work/romfs.txt
$PY - <<'EOF'
d = open('work/disc/IKARUGA.BIN.dec', 'rb').read()
open('work/main.bin', 'wb').write(d[0:0x100000])
open('work/test.bin', 'wb').write(d[0x400000:0x500000])
EOF
$PY tools/libmatch.py work/main.bin 8C020000 work/libmatch_mw2.tsv $K/*.elf.lib $K/*.elf
$PY tools/libmatch.py work/test.bin 8C020000 work/libmatch_mw_test.tsv $K/*.elf.lib $K/*.elf

# 1. import, the board's memory, Sega's routines, analysis
gh -import "$PWD/work/main.bin" -overwrite -loader BinaryLoader -loader-baseAddr 0x8C020000 \
   -processor SuperH4:LE:32:default -preScript IkSetup.java "$PWD/work/libmatch_mw2.tsv" \
   -postScript IkExport.java "$PWD/work/ghidra_out" 0 > work/ghidra_1.log 2>&1
grep -h -o "IkSetup: .*\|IkExport: .*" work/ghidra_1.log
# 2. the routines only reached through pointers (targets that start with a prologue), then the prologues in
#    what no function covers, until none are left
$PY - <<'EOF'
import struct
b = open('work/main.bin', 'rb').read(); base = 0x8c020000
G0, G1 = 0x8c077fc0, 0x8c0d5890
h = lambda a: struct.unpack_from('<H', b, a - base)[0]
t = set()
for o in range(0, len(b) - 3, 4):
    v = struct.unpack_from('<I', b, o)[0]
    if 0x0c000000 <= v < 0x0e000000: v |= 0x80000000
    if G0 <= v < G1 and v % 2 == 0 and h(v) in (0x2fe6, 0x4f22): t.add(v)
open('work/func_candidates.txt', 'w').write(''.join('%08X\n' % a for a in sorted(t)))
print(len(t), 'pointer targets with a prologue')
EOF
gh -process main.bin -preScript IkAddFuncs.java "$PWD/work/func_candidates.txt" \
   -postScript IkExport.java "$PWD/work/ghidra_out" 0 > work/ghidra_2.log 2>&1
grep -h -o "IkAddFuncs: .*" work/ghidra_2.log
for i in 1 2 3 4 5; do
    $PY tools/gapscan.py work/main.bin work/ghidra_out/functions.tsv work/gap_candidates.txt
    [ -s work/gap_candidates.txt ] || break
    gh -process main.bin -preScript IkAddFuncs.java "$PWD/work/gap_candidates.txt" \
       -postScript IkExport.java "$PWD/work/ghidra_out" 0 > work/ghidra_gap$i.log 2>&1
    grep -h -o "IkAddFuncs: .*" work/ghidra_gap$i.log
done
# 3. code read-only (the pools fold), single-precision FPU assumed, names, the task routines
gh -process main.bin -preScript IkSplit.java $TEXT_END -preScript IkFpscr.java 8C021000 8C0D588F \
   -preScript IkNames.java $NAMES > work/ghidra_3.log 2>&1
grep -h -o "IkSplit: .*\|IkFpscr: .*\|IkNames: .*" work/ghidra_3.log
export_all
# 4. routines that begin by saving a float register (fmov.s frN,@-r15): their true starts, the pieces made into
#    one (pointer targets with that first instruction, not yet a function start)
$PY - <<'PYEOF'
import struct
b = open('work/main.bin', 'rb').read(); B = 0x8C020000; G0, G1 = 0x8C078374, 0x8C0D5890
ptrs = {v for v in (struct.unpack_from('<I', b, o)[0] for o in range(0, len(b) - 3, 4)) if G0 <= v < G1}
starts = sorted(int(l.split('\t')[0], 16) for l in open('work/ghidra_out/functions.tsv') if not l.startswith('#'))
starts = [a for a in starts if G0 <= a < G1]
w = lambda a: struct.unpack_from('<H', b, a - B)[0]
cands = [x for x in sorted(ptrs) if x not in set(starts) and x % 2 == 0 and w(x) in (0xFFFB, 0xFFEB, 0xFFDB, 0xFFCB)]
bounds = sorted(set(cands) | {e for e in starts if e in ptrs})
with open('work/fpu_starts.txt', 'w') as f:
    for x in cands:
        nxt = next((e for e in bounds if e > x), G1)
        f.write('%08X %s\n' % (x, ' '.join('%08X' % e for e in starts if x < e < nxt)))
print(len(cands), 'routines start by saving a float register')
PYEOF
gh -process main.bin -preScript IkFpuStarts.java "$PWD/work/fpu_starts.txt" > work/ghidra_fpu.log 2>&1
grep -h -o "IkFpuStarts: .*" work/ghidra_fpu.log
export_all
#    and those where the function at the true start is a stub of a few bytes, the rest made into pieces of their
#    own: the pieces (up to the next routine something points to) folded back in
$PY - <<'PYEOF'
import struct
b = open('work/main.bin', 'rb').read(); B = 0x8C020000; G0, G1 = 0x8C078374, 0x8C0D5890
fs = sorted((int(l.split('\t')[0], 16), int(l.split('\t')[1])) for l in open('work/ghidra_out/functions.tsv')
            if not l.startswith('#'))
fs = [(a, s) for a, s in fs if G0 <= a < G1]
ptrs = {v for v in (struct.unpack_from('<I', b, o)[0] for o in range(0, len(b) - 3, 4)) if G0 <= v < G1}
w = lambda a: struct.unpack_from('<H', b, a - B)[0]
with open('work/fpu_starts2.txt', 'w') as f:
    for i, (a, s) in enumerate(fs):
        if w(a) not in (0xFFFB, 0xFFEB, 0xFFDB, 0xFFCB) or s > 16:
            continue
        pieces = []
        for pa, ps in fs[i + 1:]:
            if pa in ptrs:
                break
            pieces.append(pa)
        if pieces:
            f.write('%08X %s\n' % (a, ' '.join('%08X' % p for p in pieces)))
PYEOF
gh -process main.bin -preScript IkFpuStarts.java "$PWD/work/fpu_starts2.txt" > work/ghidra_fpu2.log 2>&1
grep -h -o "IkFpuStarts: .*" work/ghidra_fpu2.log
export_all
$PY tools/tasks.py work/ghidra_out work/tasks.tsv work/task_routines.txt
scripts
gh -process main.bin -preScript IkAddFuncs.java "$PWD/work/task_routines.txt" "$PWD/work/script_routines.txt" > work/ghidra_4.log 2>&1
grep -h -o "IkAddFuncs: .*" work/ghidra_4.log
export_all
$PY tools/tasks.py work/ghidra_out work/tasks.tsv work/task_routines.txt
scripts
