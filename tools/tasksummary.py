"""tasksummary.py SAMPLE.txt : from fcsample/fc_mode output, every task update routine seen at run time, the most
at once, in how many samples, with its name, creator (work/tasks.tsv), work size and draw routine, and [script]
where a stage script calls the creator. Run from ikaruga/."""
import collections
import re
import sys

names = {int(l.split('\t')[0], 16): l.split('\t')[2] for l in open('work/ghidra_out/functions.tsv') if not l.startswith('#')}
creators, sizes = collections.defaultdict(set), {}
for l in open('work/tasks.tsv'):
    if l.startswith('#'):
        continue
    c, u, d, sz, li = l.rstrip('\n').split('\t')
    if re.fullmatch('[0-9A-F]{8}', u):
        creators[int(u, 16)].add(c)
        sizes[int(u, 16)] = (sz, li, d)
script = set(int(x, 16) for x in open('work/script_routines.txt'))
seen = collections.defaultdict(collections.Counter)
for line in open(sys.argv[1]):
    m = re.match(r'\s+list (\d): (.*)', line)
    if m:
        for a, c in re.findall(r'([0-9A-F]{8})x(\d+)', m.group(2)):
            k = (int(m.group(1)), int(a, 16))
            seen[k]['max'] = max(seen[k]['max'], int(c))
            seen[k]['samples'] += 1
print('list update    most samples name                     creator(s)                      size        draw')
for (li, a), c in sorted(seen.items()):
    cr = creators.get(a, set())
    sz = sizes.get(a, ('', '', ''))
    crn = ','.join(sorted(names.get(int(x, 16), x) for x in cr))[:30]
    sc = ' [script]' if any(int(x, 16) in script for x in cr) else ''
    print(f'  {li}  {a:08X} {c["max"]:4} {c["samples"]:6}  {names.get(a, "?"):24} {crn:30} {sz[0]:>11} {sz[2]}{sc}')
