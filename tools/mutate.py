"""mutate.py FILE.c [ROUTINE...] [-n N] : are the file's tests strong enough? Each routine's C is broken on purpose in
up to N places (default 6), one at a time: a number made one bigger, < and <= swapped, > and >=, == and !=, + and -,
&& and ||. Each broken copy is compiled and run against the game's routine by its test (tools/difftest.py). A test
must catch every break that changes the compiled code; one that does not ("SURVIVED") is too weak: it passes C that
is wrong, unless the break changes nothing the routine does (a mask bit that is shifted out, a bound no input
reaches): look at each survivor, then strengthen the test or say why in the report. A break that leaves the code
the same, or does not compile, is not counted.

Prints, per routine, how many breaks its test caught. Exit 1 if any survived. Writes only under work/mutants/.
Run it on a file when its tests are done (match/GUIDE.md); it takes a few minutes (each break is compiled).
"""
import random
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / 'tools'))
import prog  # noqa: E402  (the game's program, or with IKA_PROG=test the test program)
sys.path.insert(0, str(ROOT / 'tools'))
argv = sys.argv[1:]
sys.argv = [sys.argv[0]]
import difftest as dt  # noqa: E402
import matchcheck as mc  # noqa: E402

OPS = [(r'<=', '<'), (r'>=', '>'), (r'(?<![<>=!])<(?![<=])', '<='), (r'(?<![<>=!-])>(?![>=])', '>='),
       (r'==', '!='), (r'!=', '=='), (r'&&', '||'), (r'\|\|', '&&'),
       (r'(?<![+\w])\s\+\s(?![+=])', ' - '), (r'(?<=[\w)\]])\s-\s(?![-=>])', ' + ')]
NUM = re.compile(r'(?<![\w.])(0x[0-9A-Fa-f]+|\d+)(?![\w.])')


def blank(code):
    """the code with comments and strings blanked (same length), so breaks are made only in real C"""
    out = re.sub(r'/\*.*?\*/', lambda m: ' ' * len(m.group(0)), code, flags=re.S)
    out = re.sub(r'//[^\n]*', lambda m: ' ' * len(m.group(0)), out)
    return re.sub(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'', lambda m: ' ' * len(m.group(0)), out)


def routines_in(src):
    """{name: (start, end)} of each routine's body in the source (from its address comment to the next)"""
    out, marks = {}, [m.start() for m in re.finditer(r'^/\* 8C[0-9A-F]{6}', src, re.M)] + [len(src)]
    for a, b in zip(marks, marks[1:]):
        m = re.search(r'^[A-Za-z_][\w \t\*]*?\b(\w+)\s*\([^;{]*\)\s*\{', src[a:b], re.M)
        if m:
            out[m.group(1)] = (a + m.end(), b)
    return out


def breaks(src, start, end, n, rng):
    clean = blank(src)
    cands = []
    for pat, rep in OPS:
        for m in re.finditer(pat, clean[start:end]):
            cands.append((start + m.start(), start + m.end(), rep))
    for m in NUM.finditer(clean[start:end]):
        v = int(m.group(1), 0)
        # hex is usually a mask, where +1 can change nothing that survives a shift: -1 clears its lowest bit's
        # place and sets those below, which a mask's user does see
        if m.group(1).startswith('0x'):
            rep = hex(v - 1) if v else '0x1'
        else:
            rep = str(v + 1)
        cands.append((start + m.start(), start + m.end(), rep))
    rng.shuffle(cands)
    return sorted(cands[:n])


def compile_to(src_text, stem):
    d = ROOT / 'work/mutants'
    d.mkdir(parents=True, exist_ok=True)
    c, o = d / (stem + '.c'), d / (stem + '.obj')
    c.write_text(src_text)
    r = subprocess.run([str(ROOT / 'tools/cw.sh'), str(c), str(o)], capture_output=True, text=True)
    if r.returncode != 0 or not o.exists():
        return None
    return mc.read_obj(o)


def main():
    n = int(argv[argv.index('-n') + 1]) if '-n' in argv else 6
    args = [a for i, a in enumerate(argv) if not a.startswith('-') and (i == 0 or argv[i - 1] != '-n')]
    fname = Path(args[0]).name
    want = args[1:]
    path = prog.MATCH / 'src' / fname
    src = path.read_text()
    mc.ONLY = fname
    tests, unreached = dt.load_tests(fname)
    base = dt.image()
    orig = compile_to(src, Path(fname).stem + '_orig')
    if orig is None:
        sys.exit(f'{fname} does not compile')
    orig_code = {name: code for name, code, _ in orig[0]}
    rng = random.Random(fname)
    bad = False
    for name, (a, b) in routines_in(src).items():
        if want and name not in want:
            continue
        if name not in tests:
            print(f'  {name:28} no test (graded match, or not yet tested)')
            continue
        caught = counted = 0
        survivors = []
        for k, (s0, s1, rep) in enumerate(breaks(src, a, b, n, rng)):
            text = src[:s0] + rep + src[s1:]
            got = compile_to(text, f'{Path(fname).stem}_m')
            if got is None:
                continue
            rs, objects = got
            mine = next((r for r in rs if r[0] == name), None)
            if mine is None or mine[1] == orig_code.get(name):
                continue                            # the break did not change this routine's code
            counted += 1
            linker = mc.Linker(dt.names, objects)
            for nm, code, relocs in rs:
                if nm in dt.names:
                    mc.grade(nm, dt.names[nm], code, relocs, linker, dt.funcs)
            res = dt.check_one(name, mine[1], mine[2], linker, tests[name], base, unreached)
            if res.startswith('same'):
                line = src[:s0].count('\n') + 1
                survivors.append(f'line {line}: {src[s0:s1]!r} -> {rep!r}')
            else:
                caught += 1
        state = 'ok' if not survivors else 'WEAK'
        print(f'  {name:28} {state}: caught {caught} of {counted} breaks' +
              ''.join(f'\n      SURVIVED {s}' for s in survivors), flush=True)
        bad |= bool(survivors)
    sys.exit(1 if bad else 0)


if __name__ == '__main__':
    main()
