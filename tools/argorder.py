"""argorder.py: every declaration of a routine whose float / non-float argument order differs from its definition's (harmless on
the SH-4, whose floats travel apart; wrong natively, where the order is the stack's)"""
import re, glob
from pathlib import Path
R = Path(__file__).resolve().parent.parent
addr_of, name_of = {}, {}
for f in glob.glob(str(R / 'match/names/*.tsv')) + [str(R / 'names_game.tsv'), str(R / 'names_sdk.tsv')]:
    for l in open(f):
        p = l.rstrip('\n').split('\t')
        if len(p) > 2 and p[2] == 'func':
            try: a = int(p[0], 16)
            except ValueError: continue
            addr_of[p[1]] = a; name_of.setdefault(a, p[1])
FLOAT = re.compile(r'^\s*(const\s+)?(Float|float|double|Double)\b(?!\s*\*)')
def classes(params):
    params = params.strip()
    if params in ('', 'void'): return ()
    out, depth, cur = [], 0, ''
    for ch in params:
        if ch == '(': depth += 1
        if ch == ')': depth -= 1
        if ch == ',' and depth == 0: out.append(cur); cur = ''
        else: cur += ch
    out.append(cur)
    return tuple('F' if FLOAT.match(x) and '*' not in x else ('.' if x.strip() == '...' else 'i') for x in out)
decl = re.compile(r'^[A-Za-z_][\w \*]*?\b([A-Za-z_]\w*)\s*\(([^;{]*)\)\s*;', re.M)
defn = re.compile(r'^[A-Za-z_][\w \*]*?\b([A-Za-z_]\w*)\s*\(([^;{]*)\)\s*\{', re.M)
defs, decls = {}, []
files = glob.glob(str(R / 'match/src/*.c')) + glob.glob(str(R / 'match/include/*.h'))
for f in files:
    t = open(f, errors='replace').read()
    t = re.sub(r'/\*.*?\*/', '', t, flags=re.S)
    for m in defn.finditer(t):
        key = addr_of.get(m.group(1)) or (int(m.group(1)[4:], 16) if re.fullmatch(r'FUN_[0-9a-f]{8}', m.group(1)) else m.group(1))
        defs[key] = (m.group(1), classes(m.group(2)), Path(f).name)
    for m in decl.finditer(t):
        decls.append((m.group(1), m.group(2), Path(f).name))
bad = set()
for n, params, f in decls:
    key = addr_of.get(n) or (int(n[4:], 16) if re.fullmatch(r'FUN_[0-9a-f]{8}', n) else n)
    if key not in defs: continue
    dn, dc, df = defs[key]
    c = classes(params)
    if '.' in c or '.' in dc: continue
    fl = lambda s: [i for i, x in enumerate(s) if x == 'F']
    if c != dc and (fl(c) != fl(dc) or len(c) != len(dc)) and 'F' in c + dc:
        bad.add((f, n, ''.join(c), dn, ''.join(dc), df))
for b in sorted(bad): print('%-22s %-28s %-8s  defined %s(%s) in %s' % b)
print(len(bad), 'declarations with the floats in other places than the definition')
raise SystemExit(1 if bad else 0)
