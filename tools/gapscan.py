"""gapscan.py PROGRAM.bin FUNCTIONS.tsv OUT.txt : candidate routine starts in the stretches of the game block
no function covers, by CodeWarrior's prologues (a pair of the first instructions it puts in a routine)."""
import struct, sys
b = open(sys.argv[1], 'rb').read(); base = 0x8c020000
G0, G1 = 0x8c077fc0, 0x8c0d58f4
rows = sorted((int(l.split('\t')[0], 16), int(l.split('\t')[1])) for l in open(sys.argv[2]) if not l.startswith('#'))
h = lambda a: struct.unpack_from('<H', b, a - base)[0]
FIRST = {0x2fe6, 0x4f22}
def second_ok(w1, w2):
    if w1 == 0x2fe6:   # mov.l r14,@-r15, then another save, pr, the frame, or an argument kept
        return w2 in (0x2fd6, 0x4f22, 0x6ef3, 0x2fc6) or (w2 & 0xff0f) == 0x6e03 or (w2 & 0xf000) == 0xd000
    return (w2 & 0xff00) == 0x7f00 or w2 in (0x6ef3, 0x2fe6)  # sts.l pr: then the frame
cov = []; p = G0
for a, s in rows:
    if G0 <= a < G1:
        if a > p: cov.append((p, a))
        p = max(p, a + s)
if p < G1: cov.append((p, G1))
out = []
for a, e in cov:
    for x in range(a + (a & 1), e - 2, 2):
        if h(x) in FIRST and second_ok(h(x), h(x + 2)):
            out.append(x)
open(sys.argv[3], 'w').write(''.join('%08X\n' % x for x in out))
print(len(cov), 'uncovered stretches,', sum(e - a for a, e in cov), 'bytes;', len(out), 'candidates')
