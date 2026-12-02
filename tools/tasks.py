"""tasks.py GHIDRA_OUT TASKS.tsv ROUTINES.txt : every task_create call in the decompiled C (IkExport's), as
caller, update routine, draw routine, work size and list, and the list of the update/draw routines (for
IkAddFuncs, which makes functions of those that are only labels)."""
import collections
import glob
import re
import sys

out_dir, tsv, routines = sys.argv[1:4]
cur, sites = None, []
for f in sorted(glob.glob(out_dir + '/decomp_*.c')):
    for line in open(f, errors='replace'):
        m = re.match(r'/\* ([0-9A-F]{8}) (\S+) \(', line)
        if m:
            cur = m.group(1)
            continue
        for m in re.finditer(r'task_create\(([^;]*)\);', line):
            sites.append((cur, m.group(1)))


def addr(t):
    m = re.search(r'([0-9a-f]{8})\b', t)
    return m.group(1).upper() if m else t.strip()


rows = []
for c, args in sites:
    a = [x.strip() for x in args.split(',')]
    rows.append((c, addr(a[0]) if a else '', addr(a[1]) if len(a) > 1 else '', a[2] if len(a) > 2 else '',
                 a[3] if len(a) > 3 else '?'))
with open(tsv, 'w') as f:
    f.write('# caller\tupdate\tdraw\twork size\tlist (?: the decompiler did not show it)\n')
    for r in rows:
        f.write('\t'.join(r) + '\n')
targets = sorted({t for r in rows for t in r[1:3] if re.fullmatch(r'[0-9A-F]{8}', t)})
open(routines, 'w').write(''.join(t + '\n' for t in targets))
print(len(rows), 'task_create calls,', len(targets), 'update/draw routines; by list:',
      collections.Counter(r[4] for r in rows).most_common(8))
