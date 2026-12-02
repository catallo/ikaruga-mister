"""scriptdis.py PROGRAM.bin FUNCTIONS.tsv START [START...] : list a stage script (script_run's, 8C08337C).

Each instruction is 32-bit words, the first its op (script_ops at 8C0E0010). The ops' lengths and meanings
were read from their handlers (8C082E4C-8C083348); "at P" means the instruction waits until the stage's
position (a float at 8C1E7D64 = 8C1E7D24+0x40; the script's numbers are integers times 0.0001, as printed) reaches P, then does what the op without "at" does. Unknown names print
as FUN_ addresses from FUNCTIONS.tsv (Ghidra's export).
"""
import struct
import sys

b = open(sys.argv[1], 'rb').read()
BASE = 0x8C020000
names = {}
for l in open(sys.argv[2]):
    if not l.startswith('#'):
        a, s, n = l.split('\t')[:3]
        names[int(a, 16)] = n


def w(a):
    return struct.unpack_from('<I', b, a - BASE)[0]


def f32(v):
    return struct.unpack('<f', struct.pack('<I', v))[0]


def val(v):
    if v in names:
        return names[v]
    if 0x8C000000 <= v < 0x8E000000:
        return f'{v:08X}'
    if v >= 0x80000000:
        return str(v - (1 << 32))
    return f'{v:#x}' if v > 9 else str(v)


def fx(v):  # the script's numbers: an integer, times 0.0001 (script_op05, op12, the "at" ops)
    s = v - (1 << 32) if v & 0x80000000 else v
    return f'{s * 0.0001:g}'


# op: (words, text from the words after the op)
def call(n):
    return (2 + n, lambda a: f'call {val(a[0])}(' + ', '.join(val(x) for x in a[1:1 + n]) + ')')


OPS = {
    0x00: (0, lambda a: 'stop'),
    0x01: (2, lambda a: f'begin {val(a[0])}'),
    0x02: (1, lambda a: 'count +0x26'),
    0x03: (1, lambda a: 'unless +0x26: count +0x16 (else wait)'),
    0x04: (2, lambda a: f'wait until flag +0x26+{a[0]} is 0'),
    0x05: (2, lambda a: f'wait until position {fx(a[0])}'),
    0x06: (1, lambda a: 'count +0x15, clear +0x16'),
    0x07: (1, lambda a: 'end: g_mode = the next scene (8C1E7D38; the demo: 2)'),
    0x08: call(0), 0x09: call(1), 0x0A: call(2), 0x0B: call(3), 0x0C: call(4),
    0x12: (3, lambda a: f'set {val(a[0])} = {fx(a[1])} (float)'),
    0x14: (5, lambda a: f'call14 flag +0x26+{a[0]}, {val(a[1])}, {val(a[2])}, {val(a[3])} (wait while 0)'),
    0x16: (3, lambda a: f'set {val(a[0])} = {val(a[1])}'),
    0x18: (5, lambda a: f'call18 flag +0x26+{a[0]}, {val(a[1])}, {val(a[2])}, {val(a[3])} (wait while 0)'),
    0x1A: (3, lambda a: f'op1a {fx(a[0])}, {val(a[1])} (calls 8C0832F0; wait while 0)'),
}
AT = {0x0D: 0x08, 0x0E: 0x09, 0x0F: 0x0A, 0x10: 0x0B, 0x11: 0x0C, 0x13: 0x12, 0x15: 0x14, 0x17: 0x16, 0x19: 0x18}


def dis(start, limit=4000):
    a, n = start, 0
    while n < limit:
        op = w(a)
        if op in AT:
            ln, txt = OPS[AT[op]]
            args = [w(a + 4 * (2 + k)) for k in range(ln)]
            print(f'{a:08X}  at {fx(w(a + 4)):<9} {txt(args)}')
            a += 4 * (ln + 1)
        elif op in OPS:
            ln, txt = OPS[op]
            args = [w(a + 4 * (1 + k)) for k in range(max(ln - 1, 0))]
            print(f'{a:08X}  {"":13} {txt(args)}')
            if ln == 0:
                return
            a += 4 * ln
        else:
            print(f'{a:08X}  ?? {op:#x}: not an op, stopping')
            return
        n += 1


for s in sys.argv[3:]:
    print(f'# script at {s}')
    dis(int(s, 16))
